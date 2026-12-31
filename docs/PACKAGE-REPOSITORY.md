# Package repository

Mango plans to distribute its own packages through immutable, versioned GitHub Releases. Arch and CachyOS upstream packages remain governed by their own repositories and licenses.

## Trust model

Packages, repository metadata and a SHA-256 manifest are signed. The maintainer verifies the full production key fingerprint through an independent channel. Development and QA keys are not production trust anchors. Never publish private signing keys, credentials, virtual-machine disks or firmware variable stores.

The repository entry will require trusted signatures for both the package and repository database. A complete immutable release generation must be verified before clients update to its URL. The eventual update client must use a monotonic release policy to prevent unexpected downgrade to an older generation.

## Status

An isolated QA repository of 22 packages was verified, including rejected tampered package and database signatures. The public production repository is not yet available. Do not configure pacman using this page until a production release and verified public key are published.

## Publication procedure

1. The maintainer controls a dedicated production OpenPGP signing key outside the build VM and GitHub. Keep an offline recovery/revocation copy. Never paste or upload the private key.
2. Verify the 22 build packages against the development signatures in the isolated build environment; use a reviewed package set as input to production signing. Transfer only the explicitly reviewed public package artifacts to the maintainer's signing environment.
3. Sign every Mango package, build and sign the database and files index, and sign the SHA-256 asset manifest. Pin the full public fingerprint independently. Reject QA and development keys.
4. Verify the complete generation and upload its regular files to a versioned draft GitHub Release. Include database aliases (`mango.db`, `mango.db.sig`, `mango.files`, `mango.files.sig`). Re-download the draft assets and verify every signature and hash before publishing.
5. Test strict pacman repository configuration against the published generation in an isolated VM. Promote the same verified generation into the candidate ISO only after review.

The QA asset verification was repeated on 2026-12-31: 50 manifest assets verified. Production signing and publication are still blocked until the maintainer-controlled key and a release asset upload route are available. The GitHub connection currently permits repository documentation updates but provides no release asset upload operation.
