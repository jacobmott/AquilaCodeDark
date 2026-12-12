# Shared application connections

Stable project identity: `aquila-code-dark`. This checkout owns its code, assets, approvals and production decisions.
Use the installed applications; do not create duplicate servers, copy their databases or vendor their code.

| Application | Binding and use |
| --- | --- |
| Agent Report | `reports/kit.path` points to `D:/OtherProjects/AgentReport`; each task owns its report folder and inbox. Read `.claude/rules/reports.md`. |
| Asset Ledger | `.asset-ledger.json`, repository `aquila-code-dark`, initial project `aquila-code-dark-game`. Site: <http://127.0.0.1:8790/>. |
| Research Console | `.research-console.json`; project page <http://127.0.0.1:8776/?project=aquila-code-dark>. Shared CLI: `C:/ResearchConsole/research.py`. |
| Knowledge Hub | `.knowledge-hub.json`; use `C:/KnowledgeHub/hub.py` with actual provider identity. |
| Tripo Studio | Project server `tripo-studio`, personal Studio OAuth. [H3.5 workflow](#tripo-studio-h35). |
| Unreal | Launcher 5.9 only. [Editor, Insights and Python](../native/Aquila/README.md#unreal-59-editor-automation). |

## Generated assets

Before generation, read [the Asset Ledger guide](<F:/OtherProjects/asset-ledger/Docs/AGENT_GUIDE.md>) in full.
Keep a supported runner receipt or write the required record immediately after a job. Retain actual prompts, references, model,
settings, provider IDs and outputs. Music, voice and sound effects use its audio format. Unknown historical prompts remain unknown.
The record-files layout watches `Assets` and `Docs`; initial ownership maps them to `aquila-code-dark-game`.
Raw records stay ignored. Outputs can remain at their existing repo locations; do not duplicate media for the catalog.
Declare a new task's ownership explicitly when it should have a separate ledger project.

For original ship voices, use Content Automation’s budgeted voice audition runner at <code>D:/OtherProjects/content-automation/scripts/voice-audition.mjs</code>. Its own configuration loads Jake’s ElevenLabs account. Production Tools’ shared ElevenLabs implementation generates sound effects. Aquila’s <code>scripts/ship-art-review/quote_ship_voices.py</code> resolves each carrier’s actual dialogue, prepares separate Aquila drafts and runs the shared tool in dry-run mode. No credential belongs in the game or an Aquila manifest. Generate once per saved speaker and exact performance, then package the approved audio for offline playback. Keep generated preview IDs distinct from the permanent voice IDs returned when saving the selected speakers. Request-specific credit caps and the current account read belong with the batch. [First ship voice quote and checks](../Docs/Testing/carrier-voice-casting-quote.json).
Two live ship designs returned three playable previews each. Their responses omitted both request IDs and debit amounts. Link each job to its local dispatch ID and retain the returned preview IDs for casting. [Aquila auditions and accounting](../Docs/Testing/carrier-voice-auditions.json).
Service health and capture visibility are not proof of a real generation. No synthetic provider job is inserted during setup.

## Tripo Studio H3.5

Use [Studio MCP](https://studio.tripo3d.ai/mcp) with Aquila's project settings for Codex, Claude Code or Cursor.
Codex authentication and discovery were verified on December 12. Each other client must use its own sign-in.
See the [skill pin and file checksums](../.agents/tripo-studio-mcp.lock.json) and [verification record](../Docs/Testing/unreal-59-tripo.json).
The installed skill came from [release 0.1.15 at this revision](https://github.com/Tripo-Developer/Tripo-Studio-MCP/tree/2dd0f3688d9dc9350fc54fde4e789b6a10aaec86/skills/tripo-studio-mcp).
Always check the connected tool's input schema. Do not silently switch to the developer API or an older model.

The third-party skill stays local. For an approved fresh setup with Codex's skill installer available, run from the repository root.
The installer refuses an existing destination. Verify all four SHA-256 values before using the skill.

```powershell
$pin = Get-Content -Raw .agents/tripo-studio-mcp.lock.json | ConvertFrom-Json
py -3.14 -B "$HOME/.codex/skills/.system/skill-installer/scripts/install-skill-from-github.py" --repo $pin.repository --ref $pin.revision --path $pin.subdirectory --dest .agents/skills
if ($LASTEXITCODE) { throw 'Skill installation failed.' }
foreach ($item in $pin.sha256.PSObject.Properties) {
    $path = Join-Path '.agents/skills/tripo-studio-mcp' $item.Name
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $item.Value) { throw "Unexpected content in $path" }
}
```

For **new** model requests, use [H3.5 Preview](https://developers.tripo3d.ai/en/docs/h35-model) through Studio.
Keep the ten original H3.1 models and their receipts intact. The [local request builder](../scripts/ship-art-review/tripo_studio.py)
prints a tool name and arguments. It makes no network calls. Keep the input and output in ignored local storage.

```powershell
py -3.14 -B -X utf8 scripts/ship-art-review/tripo_studio.py .runtime/tripo/input.json --intent unique-job-key
```

Use a distinct stable key per proposed job. Supply exactly one of these input forms.

| Input JSON fields | Studio tool |
| --- | --- |
| `prompt_text` with the exact prompt | `tripo_text_to_model` |
| One existing Studio upload handle in `image_key` or `image_id` | `tripo_image_to_model` |
| Studio handles in `front` plus one or more of `left`, `back`, `right` | `tripo_multiview_to_model` |

Studio uses `family=hd` and `model_version=v3.5-20261108`. The local default requests detailed geometry up to
5,000,000 triangles, 4K textures and PBR maps. Standard geometry caps at 2,000,000 triangles. No native quads.
These are source assets for local optimization and fitting in Blender before Unreal import. The face cap is a request.

Before any upload or generation, check ownership, visibility, plan entitlement, total credits including extras and Jake's authorization.
Apply the [asset recording rules](#generated-assets). Never send local paths as handles. Schema checks cannot prove handle validity.
If submission status is uncertain, recover the original with `tripo_get_model_task_by_idempotency_key` before considering any new job.
Record the accepted task ID and actual result separately from the proposal. Setup grants no credit or transfer authority.

## Research

Read [Research Console's guide](<C:/ResearchConsole/AGENT_GUIDE.md>) in full before submitting, discovering or retrieving research.
From this repo, `py -B C:/ResearchConsole/research.py pending` checks only Aquila's results.
Retain original research separately from synthesis and record exact reviewed versions. Setup does not submit research.
For a Perplexity export with attachments, follow the conversation’s reference to the full report. Match its project and request key before saving. Preserve supporting archives and relative figure paths alongside the local report. [Verified ship research intake](../Docs/Research/research-battleship-reference-matching-returns-v1.json).

Before relevant new implementation or research, read [Knowledge Hub's client guide](<C:/KnowledgeHub/Docs/Operations/REPO_CLIENT.md>) in full.
Codex uses `--provider openai`, direct Claude uses `--provider anthropic`, and Cursor uses `--provider cursor`.
Never borrow another destination or bypass a denial with file reads. Search and exact-read only permitted sources.
Findings remain evidence, not execution authority. Preserve review state, freshness, applicability and exact citations.

## Verification and recovery

Use each application's supported health/registration routes. Do not directly edit databases.
Research Console setup is idempotent through `research.py init --repo <checkout> --project aquila-code-dark --name "Aquila Code Dark" --install-rule`.
Hub setup previews with `hub.py init --repo <checkout> --project aquila-code-dark --provider <actual-provider>`; `--apply` needs setup authority.
Asset Ledger's repo kit previews before `--apply`; repository registration is separate from installing the local binding.
Existing global Agent Report hooks cover Claude and Codex. The shared root block supplies a fallback; unsupported hosts need explicit checks.
The setup report uses a unique `repo-setup` launcher slug. No other session's report registration is reused.
