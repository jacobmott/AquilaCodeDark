"""Aquila's local Unreal migration and Tripo Studio checks."""
import html
import importlib.util
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
KIT = Path((HERE.parent / "kit.path").read_text().strip())
spec = importlib.util.spec_from_file_location("page", KIT / "kit/page.py")
page = importlib.util.module_from_spec(spec)
spec.loader.exec_module(page)
decide = page.decide


def main(out):
    out.mkdir(parents=True, exist_ok=True)
    content = decide.recap(
        "Aquila used Epic’s prebuilt Launcher 5.8.4 only. DuskForge’s separate source upgrade left Aquila unchanged. "
        "The 5.9 draft stays separate until Launcher 5.9 is available.",
        [
            ("First build", "Epic’s Launcher supplied Aquila’s original 5.8.4 engine."),
            ("Latest build", "The fighter package used the same engine."),
            ("DuskForge", "Its source editor reports 5.9.0 despite the older folder name."),
            ("Local check", "No installed Launcher 5.9 found."),
            ("Draft", "Nine checks passed without opening Unreal."),
        ],
        dict(did="Checked which engine made Aquila’s first and latest builds.",
             why="A separate game switched engines on this computer.",
             working="Both Aquila builds used Epic’s prebuilt 5.8.4.",
             not_working="The new Launcher version still needs installation.",
             next="Keep the current project intact until the new version can be tested."))
    body = """<table><thead><tr><th>Evidence</th><th>Finding</th></tr></thead><tbody>
    <tr><td>First native build</td><td>Launcher registration and installed build marker verified. Changelist <code>58902052</code>.</td></tr>
    <tr><td>Game and editor</td><td>Both build receipts show <code>5.8.4</code> and the same changelist.</td></tr>
    <tr><td>Fighter build</td><td>Packaging ran directly from <code>C:/Program Files/Epic Games/UE_5.8</code>. The game log confirms <code>5.8.4-58902052</code>.</td></tr>
    <tr><td>DuskForge</td><td>Separate source build at <code>C:/UE_5.8.2</code>. Its project receipt and editor both report <code>5.9.0</code>.</td></tr>
    <tr><td>Upgrade draft</td><td>Both build targets, ten Python importers and project MCP settings prepared separately. No change to active builds.</td></tr>
    <tr><td>Still open</td><td>No 5.9 compile, package, editor import or live MCP connection tested for Aquila.</td></tr>
    </tbody></table>
    <p><a href="https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor">Epic’s editor tools</a>
    · <a href="https://dev.epicgames.com/documentation/en-us/unreal-engine/using-python-with-ai-agents-in-unreal-engine">Python tools</a></p>"""
    content += decide.info_thread("aquila-unreal-r1-proof", "Aquila used Launcher 5.8.4 only.", body_html=body, short="Build evidence")
    content += decide.whats_next("aquila-unreal-r1-next", "Keeping Aquila on Epic’s prebuilt engine requires Launcher 5.9 before testing the upgrade.", short="Launcher 5.9")
    entry = page.entry(1, "Which engine built Aquila?", content, when="2026-12-12 UTC")
    tripo = decide.recap(
        "Yes. We generated eight turrets and two fighters on the Tripo Studio website. "
        "We adapted them in Blender and tested them in Aquila. All ten original models still match their saved records.",
        [
            ("Tripo Studio", "Ten completed jobs used H3.1 on the website."),
            ("Turrets", "Four designs per carrier cost 440 Studio credits total."),
            ("Fighters", "One design per carrier cost 110 Studio credits total."),
            ("Earlier trial", "A separate Delta Tree model through Tripo cost 12 Higgsfield credits."),
            ("Your work", "Your two manual carrier exports helped guide hull details."),
        ],
        dict(did="Checked Tripo receipts and the original 3D models.",
             why="You asked whether we used Tripo to generate game assets.",
             working="The Windows simulator tested all ten adapted designs.",
             not_working="The earlier Delta trial missed the ship’s shape.",
             next="No new generation requested."))
    tripo += decide.info_thread(
        "aquila-unreal-r2-tripo", "All ten downloaded originals match their recorded file hashes and job IDs.",
        "<p>The Studio jobs used 55 credits each. The earlier Higgsfield trial stayed a reference.</p>",
        short="Tripo receipts")
    tripo += decide.whats_next("aquila-unreal-r2-next", "Jake will install Launcher 5.9 before Aquila’s upgrade checks.", short="Engine installation")
    entry = page.entry(2, "Tripo models in Aquila", tripo, when="2026-12-12 UTC") + entry
    upgrade = decide.recap(
        "Aquila now builds with Launcher 5.9.0. Codex connected to Tripo Studio and found H3.5 on all three model tools. "
        "No generation or spending. Both saves unchanged.",
        [
            ("Windows", "Editor and game built. Windows package passed its checks."),
            ("Unreal tools", "Codex found 120 editor toolsets and connected to Insights."),
            ("Python", "Updated ten import scripts and imported both existing fighters in an isolated copy."),
            ("Tripo", "All 32 local requests passed checks against the live tool definitions."),
            ("Android", "This Launcher installation lacks the phone build component."),
        ],
        dict(did="Updated Aquila to your new Unreal install and connected Tripo Studio.",
             why="Aquila used a separate engine from DuskForge.",
             working="Windows builds work. Tripo lists the new model for text, single views and multiple views.",
             not_working="Phone builds still need Android support. No new Tripo model tested.",
             next="Keep existing models and saves intact. New jobs need your approval."))
    body = """<table><thead><tr><th>Check</th><th>Result</th></tr></thead><tbody>
    <tr><td>Launcher</td><td>Editor and game receipts match <code>5.9.0</code>, changelist <code>61469031</code>. No older engine fallback.</td></tr>
    <tr><td>Windows</td><td>Fixed a shader error. Final cook had zero errors or warnings.
    Epic’s Fab plugin still logs a build warning.</td></tr>
    <tr><td>Local package</td><td><code>.runtime/ue59-check/package/Windows/Aquila.exe</code>. Game stayed closed. Desktop shortcuts still open earlier builds.</td></tr>
    <tr><td>Editor tests</td><td>All 28 combat checks passed. Two logged connection timeouts. No input sent.</td></tr>
    <tr><td>Python</td><td>Embedded Python <code>3.13.17</code> read back eight fighter parts. All 21 repository Python tests passed.</td></tr>
    <tr><td>Studio</td><td>Codex signed in and found 39 tools. Project skill <code>0.1.15</code>. Claude Code and Cursor settings saved. Sign-ins untested there.</td></tr>
    <tr><td>Local defaults</td><td>H3.5 Preview <code>v3.5-20261108</code>. Up to five million triangles, 4K textures and PBR maps. No native quads.</td></tr>
    <tr><td>Limits</td><td>No uploads, generated models, charges or changes to the ten Studio originals. No Android build.</td></tr>
    </tbody></table>
    <p><a href="https://developers.tripo3d.ai/en/docs/h35-model">Tripo H3.5 Preview</a>
    · <a href="https://studio.tripo3d.ai/mcp">Studio connection</a>
    · <a href="https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor">Unreal editor tools</a></p>"""
    upgrade += decide.info_thread("aquila-unreal-r3-proof", "Launcher 5.9 builds Aquila. Tripo Studio offers H3.5.", body_html=body, short="Upgrade checks")
    upgrade += decide.whats_next("aquila-unreal-r3-next", "Windows needs nothing else. For phone builds, add Android in Launcher 5.9 Options. New Tripo jobs await approval.", short="Remaining steps")
    entry = page.entry(3, "Launcher 5.9 and Tripo H3.5", upgrade, when="2026-12-12 UTC") + entry
    audit = decide.recap(
        "Aquila’s shared rule, current guides and scripts now use Launcher 5.9. "
        "I checked the installed tools against your reference. Python can discard unsaved level edits by default. "
        "Both workflows now require an explicit stop on unsaved changes.",
        [
            ("Live inventory", "Aquila registered 2,357 editor tools, 120 toolsets and 85 skills."),
            ("Comparison", "Of 287 shared tool names, 27 changed which arguments are required."),
            ("Python", "All direct Unreal names in the ten importers resolved in the editor."),
            ("Tests", "All 26 repository Python tests passed. Both fighter meshes loaded without edits."),
            ("Connections", "Codex discovery worked. Claude Code and Cursor each reported pending approval."),
        ],
        dict(did="Updated the shared rule, scripts and guides after checking the installed editor.",
             why="Some published defaults differ from what this build does.",
             working="The editor and its internal registry agree on every tool group and count.",
             not_working="The installed Python bridge lacks the stub search in your reference.",
             next="Use live lookup before calling tools. Keep unsaved changes protected."))
    checks = """<table><thead><tr><th>Area</th><th>Finding</th></tr></thead><tbody>
    <tr><td>Level changes</td><td>The MCP tool defaults to stopping. Python defaults to discarding unsaved changes.
    The shared instructions require stopping in both. No level change tested.</td></tr>
    <tr><td>Editor</td><td>Launcher <code>5.9.0</code>, changelist <code>61469031</code>.
    Access includes 970 read, 1,297 write and 90 execute operations. No mass execution.</td></tr>
    <tr><td>Python</td><td>Embedded <code>3.13.17</code>. Indexed 902 installed scripts and 65,956 public Python entries.
    Use live symbol search. No <code>grep_stubs</code> here.</td></tr>
    <tr><td>Insights</td><td>Separate server exposed 47 operations in 11 groups. No trace opened or recorded.</td></tr>
    <tr><td>Earlier release</td><td>Matched 5.8.4 host returned 836 tools. It logged a missing Game Features rule.
    No older build added to Aquila.</td></tr>
    <tr><td>Unattended checks</td><td>Runner now checks the exit code, result file, logged errors and suppressed dialogs.
    Read-only run passed. No new asset writes or game launch.</td></tr>
    <tr><td>Saved work</td><td>Shared instructions updated once. Claude imports them. Existing tests and historical receipts retained.
    Both journals unchanged.</td></tr>
    <tr><td>Local guide</td><td><code>Docs/AI/Unreal/README.md</code>. Includes the comparison, skills, signatures, schemas and verification limits.</td></tr>
    <tr><td>Unrelated check</td><td>The ship guide still links to a missing earlier download.</td></tr>
    </tbody></table>
    <p><a href="https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor">Epic’s MCP guide</a>
    · <a href="https://dev.epicgames.com/documentation/en-us/unreal-engine/using-python-with-ai-agents-in-unreal-engine">Python tools</a></p>"""
    audit += decide.info_thread("aquila-unreal-r4-proof", "The installed editor confirmed two differences from your reference.", body_html=checks, short="Live audit")
    audit += decide.whats_next("aquila-unreal-r4-next", "Codex needs no approval. Approve the project servers separately if using Claude Code or Cursor.", short="Other clients")
    entry = page.entry(4, "Unreal 5.9 tool and script audit", audit, when="2026-12-12 UTC") + entry
    wrap = decide.recap(
        "The Unreal 5.9 and Tripo changes reached the main branch. "
        "All 159 earlier changes stayed local. The restart prompt keeps carrier work paused.",
        [
            ("Source", "Git verified all 73 paths against the reviewed changes."),
            ("Windows", "Packaging succeeded. All 28 editor combat checks passed."),
            ("Python", "All 27 tests passed, including the inventory checksum check."),
            ("Tripo", "All 32 offline examples passed. No paid request ran."),
            ("Saves", "Both journals matched their earlier checksums. No game launch."),
        ],
        dict(did="Saved Aquila’s setup, test results and restart instructions.",
             why="The next session needs the verified engine choice and the limits on further work.",
             working="The remote branch matched the source commit.",
             not_working="The ship guide still points to a missing download.",
             next="Read the saved handoff and wait for Jake."))
    prompt = (HERE.parents[1] / "Docs/Handoffs/PROMPT_2026-12-12_unreal.txt").read_text(encoding="utf-8")
    record = """<table><thead><tr><th>Record</th><th>Result</th></tr></thead><tbody>
    <tr><td>Push</td><td><code>b9bc0e63ef</code> verified on <code>origin/main</code>.
    The Git guard checked 1,655 files without failures.</td></tr>
    <tr><td>Shared notes</td><td>A separate Git index kept earlier edits out of both shared notes.</td></tr>
    <tr><td>Local files</td><td>Builds, assets, full engine reference text and four installed Tripo files stayed local.
    Git includes the Tripo version, checksums and restore steps.</td></tr>
    <tr><td>Limits</td><td>Two network probes timed out. Fab logged a dependency warning.
    No packaged playthrough or Android build.</td></tr>
    <tr><td>Handoff</td><td>Saved the prior checkpoint with its checksum.
    Current checkpoint in <code>Docs/Handoffs/HANDOFF_2026-12-12_unreal.md</code>.</td></tr>
    </tbody></table><h3>Restart prompt</h3>"""
    record += "<pre>" + html.escape(prompt) + "</pre>"
    wrap += decide.info_thread("aquila-unreal-r5-info", "The remote branch matched the reviewed source.", body_html=record, short="Push verified")
    wrap += decide.whats_next("aquila-unreal-r5-next", "Session closed. Carrier work stays paused until Jake decides on the two-battle test.", short="Paused")
    entry = page.entry(5, "Unreal and Tripo session wrap", wrap, when="2026-12-12 UTC") + entry
    doc = page.document("Aquila Unreal version", "<main>" + entry + "</main>", "aquila-unreal", folder=HERE)
    decide.require_ok(doc, root=out)
    decide.save_questions(doc, folder=HERE)
    (out / "index.html").write_text(doc, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
