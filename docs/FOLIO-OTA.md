# Folio DS updates for RG DS Plus

By default the handheld reads GitHub Releases from [Goku039/FolioDS](https://github.com/Goku039/FolioDS/releases). A successful Actions run alone does not put an update on the device. The system needs a newer signed release and its checksum. CI results apply only to the tested commit. Changing VERSION requires building and verifying that new revision.

## On the handheld

1. Back up TF1 and current saves. Connect power, charge to at least 40% and join Wi-Fi.
2. Open Download Play on Home, or **Settings → Folio → Device → Updates → Update**. Choose **Check for updates**. Under Updates, **Test versions** includes prereleases by default. **Update check** defaults to manual. Daily checks run when Wi-Fi connects, normally after at least 20 hours. They only look for available versions.
3. Review the version, notes and size. Choose **Download**. B leaves the transfer running. A during download cancels it and keeps partial data for the next attempt. To install offline, copy the signed update TAR into `banana/updates` on TF1 and refresh the list.
4. Select the package, press A to install and A again to confirm. Leave power connected. The installer verifies the signed contents and writes and checks the inactive system slot. Restart when prompted.
5. The new slot boots on trial. The boot guard checks launcher health and can revert to the old slot on a failed trial. Verify the running version and your saves. For a manual return use **Previous version**. Shut down and remove TF2 before starting an older system. Slot rollback does not undo user data changes.

## Moving to 1.0.0

Test 18e and 18f run `0.9.0-folio.21`. Their updater only understands legacy filenames. First install a reviewed, signed bridge containing this updater and launcher, with a higher legacy number such as `0.9.0-folio.22`. Transfer it over Wi-Fi as described below and choose **Packages on TF1 → Refresh**. Confirm the installation and restart. Wait for the trial boot to finish before another update. TF1 stays in the handheld.

The bridge accepts later legacy versions and stable `1.minor.patch` packages, including `1.0.0`. Each stable component after the major version runs from 0 through 9999 without leading zeros. Comparison is numeric. A stable 1.x system rejects legacy or older packages. A planned private test could use `0.9.0-folio.23`, leaving `1.0.0` available for the final release. Never reuse a private test version for a different public payload. Previous version switches between installed slots independently of package numbering.

## Private Wi-Fi testing

Use a trusted LAN. Keep TF1 and save backups. Use a spare test card for the first trial if possible. No GitHub draft, public release, account or signing key is needed on the computer serving the package.

1. On a computer with Python 3.9+ and the `cryptography` package, use a checkout containing these tools and the device's **public** key. Put the already signed TAR and its matching single-package `SHA256SUMS-rgds-plus.txt` together. Keep the signing key offline.
2. Create an empty local folder outside the checkout for pairing. Run the example below from the checkout, substituting the computer's LAN address and actual paths. Allow incoming traffic only on your trusted network. Do not forward the port.

   ```sh
   python3 tools/folio/private_ota.py /input/banana-rgds-plus-0.9.0-folio.23.update.tar \
       --bind 192.168.1.50 --pair-dir /private/pair
   ```

3. On the handheld open **Settings → Folio → Connections → File sharing**. Set a unique name and password and enable sharing. Use SFTP with the handheld's address and verify its host key. Open the TF1 share named `banana`, then the `banana/updates` folder inside it. The full SFTP path is `/banana/banana/updates/`. Create the updates folder if necessary. For the bridge, copy only its signed TAR. After reboot, copy the new `folio-lan.txt` here. Treat the file like a password. Turn sharing off after each transfer.
4. Open **Settings → Folio → Device → Updates**. Set **Update source** to **Private Wi-Fi** and **Test versions** to **Included**. Choose **Update → Check for updates**. Verify the version and choose Download. Leave the computer running until the download finishes. Cancel and resume to test recovery if desired. Never interrupt writing. Confirm the install with power connected and restart.
5. Verify the version, both screens, preferences and disposable saves. Return **Update source** to **GitHub** and remove the pairing file from TF1. Stop the host with Ctrl+C. For a new session, replace the pairing file and check again.

The host verifies the signature and checksum before serving one package. Each launch creates a temporary HTTPS certificate, a public-key pin and a random bearer token. Sessions last up to an hour. The pairing file contains the LAN endpoint, token, pin and certificate. Anyone with the file and LAN access can fetch that package during the session. Never share the file in reports. Private checks are manual, reject redirected requests and never fall back to GitHub. The console still verifies the signed payload against its installed Folio key before writing the inactive slot.

## Preparing a release offline

Use the exact reviewed source checkout and its successful RG DS Plus image, boot and regression runs. Select a strictly increasing Folio version **before** those builds. Review redistribution rights for the actual payload. Keep private builds, user data and signing material out of releases and CI.

Download the `banana-rgds-plus` artifact. Keep the unsigned update TAR separate from the output directory. Record the TAR's SHA-256 from the image job's artifact checks on the same commit. The digest of the Actions ZIP or the disk image is different.

On a trusted offline Linux machine install a C compiler, OpenSSL development headers, squashfs-tools, Python 3.9+ and python3-cryptography. Use a clean directory on a drive with room for the input copy, extracted payload and signed copies. The following example assumes a future version .22. Supply the actual reviewed digest and path to the matching offline Ed25519 PEM key.

```sh
python3 tools/folio/prepare-ota.py \
    /input/banana-rgds-plus-0.9.0-folio.22.update.tar \
    "$REVIEWED_TAR_SHA256" "$OFFLINE_KEY_PATH" /output/folio-22
```

The tool checks the input digest, member names, sizes and payload hashes, board and version, boot confirmation marker, installed public key, updater, guard and verifier presence. It signs locally, runs the handheld's C verification code on the host and compares the signed manifest to the input payload. Discard incomplete output on error. A new signing key will not work with devices that trust the existing key.

Before distribution, validate the actual signed package on a spare TF1 with TF2 removed. Check upgrade from the previous version, both screens, restart, confirmation, rollback and preservation of disposable saves. A local fixture cannot check power loss or recovery on the physical device.

After review and explicit release approval, the GitHub release tag must match the version with a leading `v`, for example `v0.9.0-folio.22`. The two assets are the **signed output** `banana-rgds-plus-0.9.0-folio.22.update.tar` and `SHA256SUMS-rgds-plus.txt`. The unsigned CI input has the same filename. Never attach it. Preparing the package performs no upload or publication.

## Local verification

With the host launcher built, run these from the repository root. Tests use temporary keys, simulated storage and a local HTTPS feed.

```sh
python3 tools/folio/test-ota-preparation.py
python3 tools/folio/test-ota-preparation.py --stable
python3 tools/folio/test-ota-contract.py
python3 tools/folio/test-ota-contract.py --private
bash ui/tests/boot-guard.sh
```
