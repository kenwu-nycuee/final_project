# final_project
The final project of Introduction to Computers and Programming.


when starting:
cd ~/projects/fianl_project
git pull

when ending:
git status
git add .
git commit -m "完成某某功能"
git push

when executing:
g++ pacman.cpp -o pacman && wt.exe --size 90,30 wsl.exe --cd "$(pwd)" ./pacman

goal: 
Restruct moveGhostRamdon
Construct the BFS map in BFSmapMaker
Use the result of BFSmapMaker to write moveGhostBFS and moveGhostPP
Add check logic: if a ghost had been caught in a single duation, it cant be caught twice.
