# =====================================================================
#  Makefile - CUnit test suite for the Enterprise Telecom NMS
#
#  Usage (run from the tests/ directory):
#     make          -> build ./nms_tests
#     make test     -> build and run all suites
#     make clean    -> remove binary + generated data files
#
#  Prerequisite:  sudo apt-get install libcunit1-dev
#
#  NOTE: main.c is intentionally EXCLUDED - the test binary supplies
#  its own main(), globals, and scripted readInt/readString
#  (see test_support.c).
# =====================================================================

CC      = gcc
CFLAGS  = -Wall -Wextra -g -I..
LDLIBS  = -lcunit

# production modules under test (everything except main.c)
SRC_DIR = ..
MODULES = $(SRC_DIR)/login.c      \
          $(SRC_DIR)/device.c     \
          $(SRC_DIR)/monitoring.c \
          $(SRC_DIR)/fault.c      \
          $(SRC_DIR)/alarm.c      \
          $(SRC_DIR)/performance.c\
          $(SRC_DIR)/dashboard.c  \
          $(SRC_DIR)/logger.c     \
          $(SRC_DIR)/report.c

# test sources
TESTS   = test_support.c     \
          test_login.c       \
          test_device.c      \
          test_monitoring.c  \
          test_fault.c       \
          test_alarm.c       \
          test_performance.c \
          test_dashboard.c   \
          test_logger.c      \
          test_report.c      \
          test_main.c

TARGET  = nms_tests

all: $(TARGET)

$(TARGET): $(MODULES) $(TESTS) $(SRC_DIR)/nms.h test_support.h
	$(CC) $(CFLAGS) $(MODULES) $(TESTS) -o $(TARGET) $(LDLIBS)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) *.dat *.txt *.js test_stdout.tmp

.PHONY: all test clean
