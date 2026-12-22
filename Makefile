all:
	cc -std=c11 -Wall -Werror -Wextra -g -o program.out main.c io.c stack.c data_processor.c logger.c

test:
	cc -std=c11 -Wall -Werror -Wextra -g -I. -o test.out tests/test_processor.c data_processor.c io.c stack.c logger.c $$(pkg-config --cflags --libs check)
	./test.out

clean:
	rm -rf *.out *.dSYM

.PHONY: all test clean
