TESTNAME    := x2000_record_project

export CROSS_COMPILE :=$(PWD)/../../prebuilts/toolchains/mips-gcc720-glibc229/bin/mips-linux-gnu-
export CC:=$(CROSS_COMPILE)gcc

CFLAGS := -Wall -O2 -lpthread

TARGET = $(PWD)/x2000_record_project

SOURCES = $(wildcard  alg/*.c sadc/*.c tf/*.c crc/*.c tcp/*.c uart/*.c auth/*.c hash/*.c *.c)
HEADERS = $(wildcard  alg/*.h sadc/*.h tf/*.h crc/*.h tcp/*.h uart/*.h auth/*.h hash/*.h *.h)

DBGOBJFILES = $(SOURCES:%.c = debug/%.o)
RELOBJFILES = $(SOURCES:%.c = %.o)

.PHONY:clean debug release install

$(TARGET):	$(RELOBJFILES)
	$(LINK.c) -o $@ $^
$(RELOBJFILES):%.o: %.c
	$(COMPILE.c) -o $@ $^
install:$(TARGET)
	install -d $(EXEC_DIR)
	install $(TARGET) $(EXEC_DIR)
clean:
	$(RM) *.o $(TARGET)
