# Storage and recovery

Code, authored SVG templates, documentation and sanitized manifests belong in Git.
Media, raw generation receipts, secrets, scratch, caches and asset source files stay outside Git.
Asset Ledger records and report inboxes are ignored. No Git LFS or encoded-media workaround.
The existing favicon, embedded-image SVG and HTML snippet are grandfathered by exact hash in `config/git-artifact-exceptions.json`.
New or changed embedded media is refused; source-native SVG remains allowed.

## Temporary files

Jake made cleanup standard across this repository on December 20, 2026. Apply it during work and at session end.

- Keep disposable work separate from deliverables. Prefer a task-specific scratch folder. Check free space before large captures or other high-volume jobs.
- After verifying the result, remove your own unneeded scratch scripts, intermediate files, failed outputs and redundant copies. Include files left by retries. Check exact paths, ownership, links and dependencies first. Never sweep a whole work area based on age, location or file extension.
- Preserve source, original assets, saves, retained builds, test evidence, receipts, requested keeps and work still in use. Leave shared or uncertain files in place. Never delete during backup.
- Follow the [recording checks](#recordings) for footage, raw frames and report copies. Keep walkthroughs until Jake has watched them.
- Verify the intended files are gone and dependent work still works. If substantial temporary files must remain, note why and when to revisit them in the task checkpoint.

## Recordings

Jake’s rule for Aquila, December 12, 2026. Track every recording, including earlier takes, exports and copies used in reports.
Footage made for Jake to judge is **temporary**. Keep original assets, releases and footage Jake wants retained.
Keep unknown material until identified. A positive review does not turn a preview into a permanent asset.

Jake clarified the rule on December 20, 2026 after Unreal round 103. Once he has watched a walkthrough made solely for his review, remove the temporary video, its playback copies and unused capture frames after the checks below. His answer “All of them” covers the existing Aquila Unreal walkthroughs through round 102. It does not cover future viewings. Use his review of a particular walkthrough or batch to establish when he has finished. Opening the page, testing playback, a temporary label or the age of a file does not establish that. No automatic expiry.

Run the [inventory tool](../scripts/ship-art-review/recordings.py) from the repository root after capture and again after copying media.
Use the actual files and describe the task or report round. For example, with PowerShell variables pointing to the files:

```powershell
py -3.14 -B scripts/ship-art-review/recordings.py --review $take $reportCopy --purpose "Carrier flight review, round 9"
py -3.14 -B scripts/ship-art-review/recordings.py --keep $master --purpose "Approved release master"
py -3.14 -B scripts/ship-art-review/recordings.py
```

The last command refreshes the local inventory at `.runtime/recordings/inventory.json` without changing labels.
Review scripts for carrier flight, spatial duels and receiver damage record successful video exports automatically.
Register editor takes, manual exports, review audio, stills and report copies explicitly.
The scan finds common video formats and explicitly registered audio and stills. It skips linked directories, secrets and dependencies.
Check new files marked `unclassified` and `missingOrReplaced` entries. Labels follow the exact path and SHA-256.
Keep the local receipts under `.runtime/recordings/labels/` across cleanups. They rebuild the inventory.

Before cleanup, rescan and check report playback, rebuild inputs, test receipts, source use and hard links.
The inventory flags matching report media and test records. It cannot detect every reference.
Shared file names count once toward file bytes. Identical independent copies count separately. These totals do not estimate free space.
Preserve required files, review history, approvals and provenance. The tool changes only local metadata.

Preview the exact set first. Retain shared assets, material needed for tests, comparison data, requested keeps and all uncertain files. Keep the written report and decision history usable. Replace retired players with stills or a short notice and check a rebuild without the proposed removals. Keep historical test records unchanged. Their file references document what ran at test time. Compare event times and results against the saved records after footage is gone.

Keep completed removal receipts locally under <code>.runtime/recordings/retired/</code> alongside the original labels. Record only successful removals. Each JSON receipt has schema 1, <code>completedUTC</code>, <code>purpose</code> and <code>files</code>. Copy the original <code>path</code>, <code>sha256</code>, <code>bytes</code> and <code>registeredUTC</code> for each file. Rescan after cleanup. The inventory counts matching absent temporary registrations under <code>retiredReviews</code> separately from unexpected losses. [Round 104 checks](../Docs/Testing/native-recording-cleanup.json).

## Dedicated private store

Bucket: `jacobmott-aquila-code-dark`, region `us-east-1`.
All public-access blocks are enabled, ownership is BucketOwnerEnforced, encryption is AES256, policy requires TLS.
Versioning is not enabled and must remain off, matching Production Tools.
The legacy `jacobmottgithub/AquilaCodeDark/` backup prefix was made private without changing other project policies.
Old objects remain preserved. The separate `aquilacode.io` website bucket and CloudFront deployment are unchanged.

Folders retain their working paths: `src/assets`, `AllAssets`, `Tiled`, and future `Assets`, `Screenshots`, `Videos`.
`config/asset-storage.json` is the explicit backup allowlist. Secrets, diagnostics, credentials, linked directories and caches are excluded.
Source files in these asset folders include maps and authoring data; they stay with the corresponding asset backup.
Report media requires its own scoped backup configuration; default asset backup never scans the repository indiscriminately.

## Commands

Install the isolated helper environment once, without changing global Python:

```powershell
py -3.14 -m venv .venv-tools
.\.venv-tools\Scripts\python.exe -m pip install -r scripts/requirements-storage.txt
.\.venv-tools\Scripts\python.exe scripts/asset_store.py backup
```

The first call previews count, bytes and conflicts. Only under transfer authority, add `--apply --receipt .runtime/storage/<unique-name>.json`.
The helper hashes inputs, checks remote metadata, uses conditional creates and server-validated SHA-256, and reads back an immutable manifest.
It never overwrites or deletes an existing object. Changed assets stop before writes; an authorized new `--namespace revisions/<label>`
preserves both versions. An interrupted upload can resume: identical completed objects are skipped.
An upload receipt is not restore proof.

Restore preview, then add `--apply` when authorized:

```powershell
.\.venv-tools\Scripts\python.exe scripts/asset_store.py restore --manifest-key _manifests/<receipt-key>.json --target D:\Recovery\AquilaCodeDark
```

Target must be new or empty and isolated. Every restored file is checked against manifest SHA-256 and size.
Never restore directly over the working tree. Compare first, then select replacements under explicit scope.
Manifests can be listed with `aws s3 ls s3://jacobmott-aquila-code-dark/_manifests/`.
The helper uses existing AWS credentials; never copy credentials into config or receipts.

`scripts/setup_storage.py` is the guarded provisioning receipt generator, not the normal backup command.
Its default is a preview. Do not rerun apply without provisioning authority.
S3 conditional-create semantics: [AWS PutObject reference](https://docs.aws.amazon.com/boto3/latest/reference/services/s3/client/put_object.html).
