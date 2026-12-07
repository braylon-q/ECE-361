CC ?= gcc
CFLAGS := -std=c11 -Wall -Wextra

SRCS := main.c aux.c fsm.c report.c sensor.c store.c iom361_r4.c packup.c
OBJS := $(SRCS:.c=.o)
TARGET := crossing
TEST_BINS := $(patsubst %.c,%,$(wildcard tests/test_*.c))

.PHONY: all run test clean

all: $(TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET) $(TEST_BINS)
	@unit_total=0; \
	unit_passed=0; \
	unit_failed=0; \
	for test in $(TEST_BINS); do \
		echo "== $$test =="; \
		output=$$(mktemp); \
		./$$test > "$$output" 2>&1; \
		test_status=$$?; \
		cat "$$output"; \
		stats=$$(awk '/^test_.* complete:/ { total=$$3; passed=$$5; failed=$$7 } END { if (total != "") print total, passed, failed }' "$$output"); \
		if [ -n "$$stats" ]; then \
			set -- $$stats; \
			test_total=$$1; \
			test_passed=$$2; \
			test_failed=$$3; \
		else \
			test_passed=$$(grep -c '^PASS:' "$$output" || true); \
			test_failed=$$(grep -c '^FAIL:' "$$output" || true); \
			test_total=$$((test_passed + test_failed)); \
		fi; \
		if [ $$test_status -ne 0 ] && [ $$test_failed -eq 0 ]; then \
			test_total=$$((test_total + 1)); \
			test_failed=$$((test_failed + 1)); \
		fi; \
		unit_total=$$((unit_total + test_total)); \
		unit_passed=$$((unit_passed + test_passed)); \
		unit_failed=$$((unit_failed + test_failed)); \
		rm -f "$$output"; \
	done; \
	regression_output=$$(mktemp); \
	sh ./regress.sh > "$$regression_output" 2>&1; \
	regression_status=$$?; \
	cat "$$regression_output"; \
	regression_passed=$$(grep -c '^PASS  regression' "$$regression_output" || true); \
	regression_failed=$$(grep -c '^FAIL  regression' "$$regression_output" || true); \
	rm -f "$$regression_output"; \
	total_passed=$$((unit_passed + regression_passed)); \
	total_failed=$$((unit_failed + regression_failed)); \
	total=$$((unit_total + regression_passed + regression_failed)); \
	echo "Combined test summary: $$total total, $$total_passed passed, $$total_failed failed"; \
	if [ $$regression_status -ne 0 ] || [ $$total_failed -ne 0 ]; then exit 1; fi

tests/test_aux: tests/test_aux.c aux.c aux.h
	$(CC) $(CFLAGS) -I. $< aux.c -o $@

tests/test_clock: tests/test_clock.c report.c store.c report.h store.h
	$(CC) $(CFLAGS) -I. $< report.c store.c -o $@

tests/test_packup: tests/test_packup.c packup.c packup.h
	$(CC) $(CFLAGS) -I. $< packup.c -o $@

tests/test_record_compare: tests/test_record_compare.c store.c store.h
	$(CC) $(CFLAGS) -I. $< store.c -o $@

tests/test_report: tests/test_report.c report.c store.c report.h store.h
	$(CC) $(CFLAGS) -I. $< report.c store.c -o $@

tests/test_sensor: tests/test_sensor.c sensor.c iom361_r4.c sensor.h iom361_r4.h
	$(CC) $(CFLAGS) -I. $< sensor.c iom361_r4.c -o $@ -lm

tests/test_store: tests/test_store.c store.c store.h
	$(CC) $(CFLAGS) -I. $< store.c -o $@

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ -lm

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@ -lm

clean:
	rm -f $(OBJS) $(TARGET) $(TEST_BINS)
