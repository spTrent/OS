all:
	gcc -fPIC -shared lib1.c -o lib1.so -lm
	gcc -fPIC -shared lib2.c -o lib2.so
	gcc main1.c input.c -L. -l1 -Wl,-rpath,'$$ORIGIN' -o main1
	gcc main2.c input.c -o main2 -ldl
