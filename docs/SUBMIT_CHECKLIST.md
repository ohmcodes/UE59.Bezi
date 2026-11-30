# Submission checklist (Bezi Jam 15)

**Deadline: Sun Nov 30, 2026, 11:59 PM PST** (Mon Dec 1, 07:59 UTC). No late entries. No edits after submitting.

## 1. Check the builds (about 10 min)
- [ ] Play the web build locally: `powershell -File Tools\ServeWeb.ps1`, then open http://127.0.0.1:8900/ in Chrome. Click to start and play two or three levels.
- [ ] Optional: run the Windows build `Build\Win64\Bezi.exe`.
- [ ] Zips exist: `Build\Itch\ParadoxWorkshop-Web.zip` and `Build\Itch\ParadoxWorkshop-Win64.zip`. If not, run `powershell -File Tools\ZipForItch.ps1`.

## 2. Create the itch.io project (as a draft first)
- [ ] itch.io > Upload new project. Title: **Paradox Workshop**. Kind: **HTML**. Copy the text from `docs/ITCH_PAGE.md`.
- [ ] Upload `ParadoxWorkshop-Web.zip` and tick **This file will be played in the browser**.
- [ ] Upload `ParadoxWorkshop-Win64.zip`, platform Windows.
- [ ] Embed options: 1280x720, **SharedArrayBuffer support ON**, fullscreen button ON.
- [ ] Save, then **re-open Edit game and confirm SharedArrayBuffer is still ticked** (the new-project form can drop it).
- [ ] Add the cover image `docs/media/itch/cover_630x500.png` (or the sharper `cover_1260x1000.png`) and the screenshots `docs/media/itch/screenshot_1..5.png` (1280x720).
- [ ] Open the draft page in Chrome and confirm the game boots inside itch.

## 3. Submit to the jam
- [ ] https://itch.io/jam/bezi-jam-15 > Submit your project > pick Paradox Workshop.
- [ ] Fill in the form: engine **Unreal Engine 5.9**; tools: Claude Code, Visual Studio, Python; Bezi not used.
- [ ] Credits: list team members and third-party assets (see `CREDITS.md`).
- [ ] Tick: read the rules, all members listed, assets credited, made during the jam.
- [ ] Set the project to **Public**, then submit.

## 4. Devlog (needed for eligibility; by the voting deadline, Dec 6)
- [ ] Post `docs/DEVLOG.md` in the Bezi Discord **#bezi-showcase** with the **Bezi Jam** tag, the game title and the submission link.
- [ ] Add the devlog text in the comments of the submission during voting.

## 5. During voting (until Dec 6)
- [ ] Rate at least 5 other games on Jamlytics (required before your ratings count).
