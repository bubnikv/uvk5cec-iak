# Usage: w.ps1 "bash sizes3.sh none sync"   runs a command in this folder inside WSL
param([string]$cmd)
$p = (wsl -d Ubuntu-24.04 -- wslpath -a ($PSScriptRoot -replace '\\','/')).Trim()
wsl -d Ubuntu-24.04 -- bash -c "cd '$p' && $cmd"
