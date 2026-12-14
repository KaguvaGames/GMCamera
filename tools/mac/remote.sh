#!/bin/bash
# Laptop (Git Bash): runs the command given on stdin on the Mac mini, in this repo's copy there.
ssh -o BatchMode=yes macmini 'export PATH=$HOME/tools/bin:$PATH; cd ~/Github/GMCamera && bash -s'
