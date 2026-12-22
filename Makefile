all:
	cc -std=c11 -Wall -Werror -Wextra -O2 -o program.out main.c io.c data_processor.c logger.c

test:
	cc -std=c11 -Wall -Werror -Wextra -g -I. -o test.out tests/test_processor.c data_processor.c io.c $$(pkg-config --cflags --libs check)
	./test.out

coverage: clean
	cc -std=c11 -Wall -Werror -Wextra -g --coverage -I. -o test.out tests/test_processor.c data_processor.c io.c $$(pkg-config --cflags --libs check)
	./test.out
	gcov -n *.gcda

valgrind: all test
	CK_FORK=no valgrind --leak-check=full --error-exitcode=1 ./test.out
	valgrind --leak-check=full --error-exitcode=1 ./program.out

docker:
	docker build --platform linux/amd64 -t msg_processor .
	docker run --rm -it --platform linux/amd64 msg_processor sh -c 'make valgrind; exec bash'

clean:
	rm -rf *.out *.dSYM *.gcno *.gcda

.PHONY: all test coverage valgrind docker clean
