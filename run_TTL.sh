#!/bin/bash
cmake --build ./build --config Debug --target TT_Linux
sudo ./build/TT_Linux
echo "Exit"