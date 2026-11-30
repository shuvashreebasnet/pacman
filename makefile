all: pacman_raylib 
pacman_raylib: pacman_raylib.c
	gcc -o pacman_raylib pacman_raylib.c -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
