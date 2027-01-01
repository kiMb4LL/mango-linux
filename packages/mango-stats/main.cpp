#include "ui/application.h"
#include "ui/status_item.h"
#include "ui/label.h"
#include "ui/theme.h"
#include <cmath>
#include "ui/icon.h"
#include "ui/view.h"
#include "ui/color_mixer.h"
#include "base/timer.h"
#include "base/process.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <cstdint>
using namespace cutefish;
using namespace std::chrono_literals;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
struct Cpu { uint64_t total=0,idle=0; };
struct Net { std::string device; uint64_t rx=0,tx=0; };
static std::optional<Cpu> cpuCounters() {
    std::ifstream f("/proc/stat"); std::string key; std::array<uint64_t,8> v{};
    if(!(f>>key)||key!="cpu") return {};
    for(auto &x:v) if(!(f>>x)) return {};
    Cpu c; for(auto x:v) c.total+=x; c.idle=v[3]+v[4]; return c;
}
static std::optional<int> memoryPercent() {
    std::ifstream f("/proc/meminfo"); std::string line; uint64_t total=0,available=0; bool found=false;
    while(std::getline(f,line)){ std::istringstream s(line); std::string k; uint64_t n; if(!(s>>k>>n)) continue; if(k=="MemTotal:") total=n; if(k=="MemAvailable:"){available=n;found=true;} }
    if(!total||!found) return {};
    return int(100.0*(total-std::min(total,available))/total+0.5);
}
static std::optional<int> gpuPercent() {
    std::error_code ec; std::optional<int> best;
    for(const auto &p: fs::directory_iterator("/sys/class/drm",ec)) {
        std::string name=p.path().filename().string(); if(name.rfind("card",0)!=0||name.size()<5||name.find_first_not_of("0123456789",4)!=std::string::npos) continue;
        int v; std::ifstream f(p.path()/"device/gpu_busy_percent"); if(f>>v) best=std::max(best.value_or(0),std::clamp(v,0,100));
    }
    return best;
}
static std::string defaultInterface() {
    std::ifstream f("/proc/net/route");std::string line,best; unsigned long metricBest=~0UL; std::getline(f,line);
    while(std::getline(f,line)){std::istringstream s(line);std::string iface,dest,gateway,flags;unsigned long ref,use,metric;if(!(s>>iface>>dest>>gateway>>flags>>ref>>use>>metric))continue;try{if(dest=="00000000"&&(std::stoul(flags,nullptr,16)&1)&&metric<metricBest){best=iface;metricBest=metric;}}catch(...) {} }
    if(!best.empty())return best;
    std::ifstream f6("/proc/net/ipv6_route"); while(std::getline(f6,line)){std::istringstream s(line);std::string dest,prefix,src,sp,next,metric,ref,use,flags,iface;if((s>>dest>>prefix>>src>>sp>>next>>metric>>ref>>use>>flags>>iface)&&dest==std::string(32,'0')&&prefix=="00"&&iface!="lo")return iface;}return {};
}
static std::optional<Net> networkCounters(){std::string iface=defaultInterface();if(iface.empty())return {};auto d=fs::path("/sys/class/net")/iface/"statistics";Net n{iface};std::ifstream rx(d/"rx_bytes"),tx(d/"tx_bytes");if(!(rx>>n.rx)||!(tx>>n.tx))return {};return n;}
static std::string pct(std::optional<int> n){return n?std::to_string(*n)+"%":"—";}
static std::string rate(double n){if(n<0)return "—";std::ostringstream s;s.imbue(std::locale::classic());if(n>=1e9)s<<std::fixed<<std::setprecision(1)<<n/1e9<<" GB/s";else if(n>=1e6)s<<std::fixed<<std::setprecision(1)<<n/1e6<<" MB/s";else if(n>=1000)s<<std::fixed<<std::setprecision(0)<<n/1e3<<" KB/s";else s<<std::fixed<<std::setprecision(0)<<n<<" B/s";return s.str();}
struct Reading { std::string cpu,ram,gpu,net; std::string text() const { return cpu+"   "+ram+"   "+gpu+"   "+net; } };
class Sampler {
    std::optional<Cpu> lastCpu;std::optional<Net> lastNet;Clock::time_point lastTime=Clock::now();
public:
    Reading sample(){auto now=Clock::now();auto c=cpuCounters();auto n=networkCounters();double elapsed=std::chrono::duration<double>(now-lastTime).count();std::optional<int> cpu;double down=-1,up=-1;
        if(c&&lastCpu&&c->total>lastCpu->total&&c->idle>=lastCpu->idle){auto dt=c->total-lastCpu->total,di=c->idle-lastCpu->idle;cpu=int(100.0*(dt-std::min(dt,di))/dt+0.5);}
        if(n&&lastNet&&n->device==lastNet->device&&n->rx>=lastNet->rx&&n->tx>=lastNet->tx&&elapsed>0){down=(n->rx-lastNet->rx)/elapsed;up=(n->tx-lastNet->tx)/elapsed;}
        lastCpu=c;lastNet=n;lastTime=now;return {"CPU "+pct(cpu),"RAM "+pct(memoryPercent()),"GPU "+pct(gpuPercent()),"↓ "+rate(down)+"  ↑ "+rate(up)};
    }
};
static void registerGlyphs() {
    ui::Icon::registerGlyph("mango-cpu", R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="black" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><rect x="5" y="5" width="14" height="14" rx="2"/><rect x="9" y="9" width="6" height="6" rx="1"/><path d="M9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3"/></svg>)svg");
    ui::Icon::registerGlyph("mango-ram", R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="black" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><rect x="2" y="6" width="20" height="11" rx="1.5"/><path d="M6 17v3m4-3v3m4-3v3m4-3v3M6 10v3m4-3v3m4-3v3m4-3v3"/></svg>)svg");
    ui::Icon::registerGlyph("mango-gpu", R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="black" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="5" width="19" height="13" rx="2"/><circle cx="10" cy="11.5" r="3.5"/><path d="M10 8v7m-3.5-3.5h7M17 9h2m-2 5h2M6 18v2m4-2v2M1 8v12"/></svg>)svg");
    ui::Icon::registerGlyph("mango-network", R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="black" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M4 15h6m-3-3v8m-3-3 3 3 3-3M14 9h6m-3-5v8m-3-5 3-3 3 3"/><path d="M4 5h6M14 19h6"/></svg>)svg");
}
class StatsView : public ui::View {
    std::array<ui::Icon*,4> icons{};
    std::array<ui::Label*,4> labels{};
    std::array<double,4> widths{77,78,77,179};
public:
    StatsView() {
        const std::array<std::string,4> names={"mango-cpu","mango-ram","mango-gpu","mango-network"};
        for(size_t i=0;i<4;i++){icons[i]=addChild<ui::Icon>(names[i],16);labels[i]=addChild<ui::Label>();auto *l=labels[i];l->setFontFamily("");l->setFontSize(10.0*4.0/3.0);l->setWeight(400);l->setFontFeatures({{"tnum",1}});l->setVerticallyCentered(true);l->setSubpixelAntialiasing(false);l->setElide(ui::Label::Elide::None);}
        setToolTip("Mango Stats – Klick: Systemmonitor öffnen");setCursorShape(ui::CursorShape::Pointer);
    }
    void setReading(const Reading &r){labels[0]->setText(r.cpu);labels[1]->setText(r.ram);labels[2]->setText(r.gpu);labels[3]->setText(r.net);}
    void setForeground(ui::Color c){for(size_t i=0;i<4;i++){icons[i]->setColor(ui::ColorRecipe(c));labels[i]->setColor(ui::ColorRecipe(c));}}
    double fitWidth(bool reset=false) {
        if(reset) widths={77,78,77,179};
        for(size_t i=0;i<4;i++) widths[i]=std::max(widths[i],std::ceil(labels[i]->sizeHint().width)+22);
        requestLayout();
        double total=0; for(auto w:widths) total+=w+5;
        return total-25;
    }
    bool acceptsPointer() const override{return true;}
protected:
    void layout() override {double x=0,h=geometry().height;for(size_t i=0;i<4;i++){if(i<3){icons[i]->setGeometry({x,(h-16)/2,16,16});labels[i]->setGeometry({x+20,0,widths[i]-20,h});}else{icons[i]->setVisible(false);labels[i]->setGeometry({x,0,widths[i]-20,h});}x+=widths[i]+5;}}
    void pointerRelease(const ui::PointerEvent &e) override{if(e.button==ui::MouseButton::Left)base::Process::startDetached("/usr/bin/cutefish-system-monitor");}
};
int main(int argc,char**argv){Sampler sampler;if(argc>1&&std::string(argv[1])=="--sample"){sampler.sample();std::this_thread::sleep_for(1s);std::cout<<sampler.sample().text()<<'\n';return 0;}
    ui::Application app(argc,argv);app.setApplicationId("mango-stats");if(!ui::StatusItem::isSupported()){std::cerr<<"Native status items not supported by this compositor\n";return 2;}
    registerGlyphs();ui::StatusItem item;item.setIdentifier("org.mango.Stats");item.setWidth(406);auto label=std::make_unique<StatsView>();auto *view=label.get();view->setForeground(item.foregroundColor());item.setContentView(std::move(label));
    item.onAppearanceChanged=[&]{view->setForeground(item.foregroundColor());};
    bool placed=false;item.onScreenRectChanged=[&]{auto r=item.screenRect();if(!placed&&r.width>0&&r.height>0){std::cout<<"Native status item placed: "<<r.width<<"x"<<r.height<<std::endl;placed=true;}};
    item.onConfigured=[&]{std::cout<<"Menu bar configured: height="<<item.height()<<" maxWidth="<<item.maximumWidth()<<std::endl;};
    auto fit=[&](bool reset){auto width=view->fitWidth(reset);if(item.width()!=width)item.setWidth(width);};
    auto fontChanged=[&]{fit(true);std::cout<<"System font: "<<ui::Theme::current().fontFamily<<"; status width: "<<item.width()<<std::endl;};
    auto themeSubscription=ui::Theme::changed().connect(fontChanged);
    auto sample=[&]{view->setReading(sampler.sample());fit(false);};sample();fontChanged();item.show();base::Timer timer(&app.loop());timer.onTimeout=sample;timer.start(1s);return app.run();}
