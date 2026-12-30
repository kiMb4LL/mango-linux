# Release gates

Mango is not yet a production distribution. A release must have a unique version and verifiable build inputs.

## Required qualification

- [x] Installed-system Secure Boot in a disposable UEFI VM using test keys.
- [x] Btrfs snapshot boot with Secure Boot enabled and CachyOS kernel.
- [x] Snapshot rollback, normal reboot and signed EFI fallback in the VM.
- [x] Signed live-image proof of concept: verified SquashFS copied into RAM and Cutefish desktop reached using a test trust root.
- [ ] Modified live filesystem rejected in an independent negative test.
- [ ] Signed live USB boot and physical hardware qualification.
- [ ] Safe key persistence and rollback across package/kernel changes.
- [ ] Production signing key controlled by the maintainer, never included in an artifact.
- [ ] Verify all package and database signatures, release asset hashes and pinned signer identity.
- [ ] Final installer regression and recovery tests on dedicated virtual disks.
- [ ] Public release announcement only after review.

This checklist is a record of the current development qualification, not a production security guarantee.
