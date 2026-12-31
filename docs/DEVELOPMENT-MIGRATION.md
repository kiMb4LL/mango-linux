# Developer environment migration

The development environment must be recoverable before the workstation is reinstalled. This is a gate, not evidence that the whole source tree is already published.

## Recovery set

- Reviewed project source: package recipes and pins, build profiles, installer code, tests, build and QA scripts, documentation, and license notices.
- A private, checksum-verified backup of both the development and nested build source trees; preserve build evidence, exact candidate ISO and signed package generation separately.
- A consistent offline backup of the current development VM, including its virtual disk backing chain and domain XML, saved to storage that will not be erased by the workstation reinstall. Test recovery before deleting the original.
- Fresh Arch development VM on Mango with KVM enabled; rebuild the toolchain using the documented package inputs and run the test suite. Re-enroll a new agent identity instead of copying credentials into published source.

## Publication boundaries

The public repository receives reviewed source, license notices, instructions, signed release packages, public certificates and release hashes. Never commit private keys, SSH or agent identity files, VM disks, firmware variable stores, private logs, or signing passphrases. The production repository-signing key and live ISO signing key are separate from QA keys and device-local Secure Boot keys.

The maintainer plans to keep production signing material in a protected signing environment on Horst and an encrypted offline backup on Feldpausch NAS. Do not mount that key store into the development VM. Only approved signatures and public keys leave the signing environment.

## Current checkpoint

The internal installer regression ISO for 2026-12-31 has built successfully. Installation, reboot, Secure Boot state retention and rollback qualification are still required. The source backup has been staged in the existing development VM; external backup and public source publication are not yet verified. Do not erase the existing development environment until recovery has been tested.
