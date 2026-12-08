# Beginner guide: upload Multi-GCC CNN project to GitHub

This guide starts with **no GitHub or Git knowledge**. You already have a project ZIP with the code, trained model, README, results and `.gitignore`.

## Part A — easiest: GitHub website (no command line)

1. Download `Multi-GCC-CNN-GitHub-Ready.zip` and right-click **Extract All** in Windows.
2. Open the extracted folder `Multi-GCC-CNN-TMS320C6748`. You should see `README.md`, `.gitignore`, `python`, `ccs`, `model`, `results`, `data`, `baselines`, `docs`.
3. Open https://github.com and log in (or create an account).
4. Open https://github.com/new to create a repository.
5. Enter repository name **`Multi-GCC-CNN-TMS320C6748`** and description **`CNN-based Multi-GCC time-delay estimation on TI TMS320C6748 (PyTorch + CCS)`**.
6. Select **Public** (anyone can view) or **Private** (invitation required).
7. Do **NOT** check *Add a README*, *Add .gitignore*, or create an automatic license: all necessary files are already prepared. Click **Create repository**.
8. On the empty repo page, select **uploading an existing file** (or **Add file → Upload files**, if shown).
9. In Windows File Explorer, open your **extracted project folder**. Select its contents — `README.md`, `.gitignore`, `python/`, `ccs/`, `model/`, etc. — and drag them onto GitHub's upload area. **Do not drag the ZIP file.** The top level of GitHub must show `README.md` directly.
10. Confirm the upload queue includes paths like `python/train_export.py`, `ccs/main_ccs_end_to_end.c`, `model/cnn_model.pth`, `model/metrics.json` and `README.md`. If your browser does not preserve folders, use the GitHub Desktop alternative below instead of flattening the folders.
11. Enter commit message: **`Initial commit: Multi-GCC CNN and TMS320C6748 implementation`**. Click **Commit changes**.
12. Refresh the repo page. Check that GitHub displays your README and the expected folders. Your repo link will look like `https://github.com/YOUR_USERNAME/Multi-GCC-CNN-TMS320C6748`.
13. Copy that link to share with friends or your professor.

**Important:** The project ZIP is an archive for downloading; you need to upload the **extracted files**, not merely the ZIP. The original IEEE paper PDF should not be uploaded without permission: the README links to the source.

## Part B — GitHub Desktop (recommended for future updates; no commands)

1. Install **GitHub Desktop** from https://desktop.github.com/ and sign in.
2. If you already created a **GitHub website repository** using Part A, use **File → Clone repository** in GitHub Desktop, select that repo, choose the local folder and click Clone. You can then edit files in the cloned folder and use GitHub Desktop to commit/push.
3. Alternatively, if you have **not created the GitHub website repo yet**, choose **File → Add local repository**, select the extracted project folder; if it isn't a Git repository, use the prompt to create one there. Commit the initial files, then click **Publish repository** (do not publish another separate repository if you used Part A).
4. For future changes: edit files → open GitHub Desktop → review **Changes** → enter a short summary → **Commit to main** → **Push origin**.
5. Use **Repository → View on GitHub** to confirm the update is online.

## Part C — terminal method (optional, if you want to learn Git commands)

Only use this on a **new, empty GitHub repo** created without an initial README. In VS Code, open the extracted folder, then **Terminal → New Terminal**. Install Git if `git --version` does not work.

```bash
git init
git branch -M main
git add .
git status
git commit -m "Initial commit: Multi-GCC CNN and DSP implementation"
git remote add origin https://github.com/YOUR_USERNAME/Multi-GCC-CNN-TMS320C6748.git
git push -u origin main
```

Replace `YOUR_USERNAME`. GitHub may open a browser to sign you in. If Git asks you to set your identity, configure a name and a GitHub-associated email using `git config --global user.name "Your Name"` and `git config --global user.email "your-real-email@example.com"` (replace with your preferred email). Do not put tokens or passwords in source files.

On later changes:

```bash
git add .
git commit -m "Describe what changed"
git push
```

## What is and is not in the repo

**Included:** Training script and dataset-regeneration script, actual trained C header and PyTorch state dictionary, six-GCC C program, inference C program, verification fixtures, model results, baseline comparison, README and `.gitignore`.

**Not included:** Full generated `.npz` dataset (regenerable), the IEEE publisher PDF, personal Google Drive/Colab data, CCS build output and temporary folders, and unprovided physical-board screenshots/logs.

The team reports successful board execution. For reproducibility, add actual hardware outputs later using `docs/HARDWARE_TESTING.md`.

## Sharing with your friend

- A **public** repository can be viewed via the URL by anyone. Your friend can download it from GitHub using **Code → Download ZIP**.
- To let your friend **edit** your repository, go to **Settings → Collaborators → Add people** (wording may vary) and invite their GitHub username. They must accept.
- For a **private** repository, invite the friend as a collaborator before they can view it.

Useful GitHub instructions:
- https://docs.github.com/en/repositories/working-with-files/managing-files/adding-a-file-to-a-repository
- https://docs.github.com/en/desktop/overview/creating-your-first-repository-using-github-desktop
