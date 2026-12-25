# Contributing to AAHA Drive

Keep changes focused on the desktop wrapper, packaging or desktop integration. Follow [the privacy boundary](PRIVACY.md). Use [the security policy](SECURITY.md) for vulnerabilities.

## Check the change

Target the appropriate development branch. Review the entire Qt change, including its workflows and package scripts, before integration into protected `master`. Test both build identities with CMake and CTest and run the Fedora package checks in the pinned Fedora container. Use synthetic data and disposable profiles. Keep the renderer sandbox, certificate checks and origin restrictions enabled. Never include real account data or browser profiles in a contribution.

For a Tauri-only change, use the legacy build instructions on its branch. Do not run a release publisher to test a pull request.

## Rights and provenance

- Sign off each code commit under the [Developer Certificate of Origin 1.1](https://developercertificate.org/) if you can make that certification. Use `git commit --signoff` with your own identity. Never certify another contributor's work on their behalf.
- AAHA code, packaging, the existing README and privacy notice use Apache-2.0. New public guides and the security policy use CC BY 4.0. Respect the license stated on the file.
- For documents and artwork, record the author, source, license, changes and your authority to contribute the material. The AAHA Drive cloud folder is CC BY 4.0. The earlier preview icon remains Apache-2.0. These licenses do not grant trademark rights.
- Identify third-party materials and their terms before including them. Keep the wrapper visually independent from the hosted service. See [NOTICE](NOTICE).
