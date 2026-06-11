OBJ:= $(patsubst %.c,%.o,$(wildcard *.c))

shell.out: $(OBJ)
	gcc -o $@ $^
clean:
	rm *.o shell.out