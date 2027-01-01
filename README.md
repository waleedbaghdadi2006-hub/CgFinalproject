# Computer Graphics Project

## Get the project

Clone the repository once:

```bash
git clone https://github.com/waleedbaghdadi2006-hub/CgFinalproject.git
cd CgFinalproject
```

To get the latest changes later, open a terminal in the project folder and run:

```bash
git pull origin main
```

## Already created an empty project?

An independently created Visual Studio project is not connected to this GitHub repository, so `git pull` from that folder will not work. Clone the shared repository into a separate folder and use the project files from that clone:

```bash
cd path/to/your/projects
git clone https://github.com/waleedbaghdadi2006-hub/CgFinalproject.git CgFinalproject-shared
cd CgFinalproject-shared
```

Open `CgFinalProject.vcxproj` from the cloned folder in Visual Studio. To keep the same folder name, first close Visual Studio and rename or move your empty project folder, then clone the repository using the desired folder name. Copy any work you want to keep into the clone. From then on, run `git pull origin main` in the cloned repository to get updates.

## Work together

Before starting work, pull the latest changes. After editing, save and share your changes with:

```bash
git add .
git commit -m "Describe your changes"
git push origin main
```

Pushing directly requires the repository owner to add you as a collaborator. Otherwise, create a fork, push your changes to the fork, and open a pull request to this repository.

## Open the project

Open `CgFinalProject.vcxproj` with Visual Studio. Build artifacts and per-user Visual Studio settings are excluded from Git.
