# Building and running
To build and run the program, kindly transfer the entire 'package' subdirectory onto one of the Ubuntu machines provided by the School of Computing, as this is the preferred platform.
Once in the directory 'package' on the SoC machine, the program can be compiled using the command 'make release'.
After issuing this command, the program can be run using the command 'make run'.
At this point, all that needs to be done to produce the sample output image is to follow the onscreen prompts.

# Project structure
The code for all geometry intersection is found under the 'package/geometry' subfolder.
The code for all computing light source directions is found under 'package/light'.
driver.cpp holds the main routine, the recursive ray casting function, and a small set of helper functions.
