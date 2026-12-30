# Package repository

Mango plans to distribute its own packages through immutable, versioned GitHub Releases. Arch and CachyOS upstream packages remain governed by their own repositories and licenses.

## Trust model

Packages, repository metadata and a SHA-256 manifest are signed. The maintainer verifies the full production key fingerprint through an independent channel. Development and QA keys are not production trust anchors. Never publish private signing keys, credentials, virtual-machine disks or firmware variable stores.

The repository entry will require trusted signatures for both the package and repository database. A complete immutable release generation must be verified before clients update to its URL. The eventual update client must use a monotonic release policy to prevent unexpected downgrade to an older generation.

## Status

An isolated QA repository of 22 packages was verified, including rejected tampered package and database signatures. The public production repository is not yet available. Do not configure pacman using this page until a production release and verified public key are published.
