# smallsh
An abbreviated feature set Unix shell.

## Build
gcc --std=gnu99 -o smallsh *.c

## Supported Features
1. Input and output redirection
1. Builtin commands: exit, ls, and status
1. Handles comments using '#' symbol
1. Run background processes using trailing '&'
1. Switch between background and foreground mode using ctrl + z

