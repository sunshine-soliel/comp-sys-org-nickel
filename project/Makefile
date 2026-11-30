CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra
LDLIBS = -lm
# Tests are built with the sanitizers. -fno-sanitize-recover=all makes UBSan
# stop the program (instead of printing and going on), so a problem fails the test.
SAN    = -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g

# Every source file but main.c (test_clock.c brings its own copy of main.c)
MODULES = sensor.c fsm.c store.c aux.c report.c status.c bits.c scenario.c iom361_r4.c
SRCS   = main.c $(MODULES)
OBJS   = $(SRCS:.c=.o)
HDRS   = sensor.h fsm.h store.h aux.h report.h status.h bits.h scenario.h iom361_r4.h

# One line per unit test program; each step adds its own
UNIT_TESTS = tests/test_status tests/test_fsm tests/test_sensor tests/test_aux tests/test_store tests/test_report tests/test_clock

all: microwave

microwave: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o microwave $(LDLIBS)

main.o: main.c $(HDRS)
	$(CC) $(CFLAGS) -c main.c -o main.o

sensor.o: sensor.c sensor.h bits.h iom361_r4.h
	$(CC) $(CFLAGS) -c sensor.c -o sensor.o

fsm.o: fsm.c fsm.h
	$(CC) $(CFLAGS) -c fsm.c -o fsm.o

store.o: store.c store.h sensor.h fsm.h
	$(CC) $(CFLAGS) -c store.c -o store.o

aux.o: aux.c aux.h
	$(CC) $(CFLAGS) -c aux.c -o aux.o

report.o: report.c report.h store.h sensor.h fsm.h
	$(CC) $(CFLAGS) -c report.c -o report.o

status.o: status.c status.h bits.h fsm.h
	$(CC) $(CFLAGS) -c status.c -o status.o

scenario.o: scenario.c scenario.h
	$(CC) $(CFLAGS) -c scenario.c -o scenario.o

bits.o: bits.c bits.h
	$(CC) $(CFLAGS) -c bits.c -o bits.o

iom361_r4.o: iom361_r4.c iom361_r4.h
	$(CC) $(CFLAGS) -c iom361_r4.c -o iom361_r4.o

# ---- tests ----------------------------------------------------------------

# The whole program again, with the sanitizers, for the scenario tests
tests/microwave_san: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SAN) $(SRCS) -o tests/microwave_san $(LDLIBS)

tests/test_status: tests/test_status.c tests/check.h status.c status.h bits.c bits.h fsm.h
	$(CC) $(CFLAGS) $(SAN) tests/test_status.c status.c bits.c -o tests/test_status $(LDLIBS)

tests/test_fsm: tests/test_fsm.c tests/check.h fsm.c fsm.h
	$(CC) $(CFLAGS) $(SAN) tests/test_fsm.c fsm.c -o tests/test_fsm $(LDLIBS)

tests/test_sensor: tests/test_sensor.c tests/check.h sensor.c sensor.h bits.c bits.h iom361_r4.c iom361_r4.h fsm.h
	$(CC) $(CFLAGS) $(SAN) tests/test_sensor.c sensor.c bits.c iom361_r4.c -o tests/test_sensor $(LDLIBS)

tests/test_aux: tests/test_aux.c tests/check.h aux.c aux.h
	$(CC) $(CFLAGS) $(SAN) tests/test_aux.c aux.c -o tests/test_aux $(LDLIBS)

tests/test_store: tests/test_store.c tests/check.h store.c store.h sensor.h fsm.h
	$(CC) $(CFLAGS) $(SAN) tests/test_store.c store.c -o tests/test_store $(LDLIBS)

tests/test_report: tests/test_report.c tests/check.h report.c report.h store.c store.h sensor.h fsm.h
	$(CC) $(CFLAGS) $(SAN) tests/test_report.c report.c store.c -o tests/test_report $(LDLIBS)

# Includes main.c; -DTESTING leaves main.c's main() out
tests/test_clock: tests/test_clock.c tests/check.h $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SAN) -DTESTING tests/test_clock.c $(MODULES) -o tests/test_clock $(LDLIBS)

test: microwave tests/microwave_san $(UNIT_TESTS)
	sh tests/run_tests.sh tests/microwave_san $(UNIT_TESTS)

clean:
	rm -f microwave $(OBJS) tests/microwave_san $(UNIT_TESTS)

.PHONY: all test clean