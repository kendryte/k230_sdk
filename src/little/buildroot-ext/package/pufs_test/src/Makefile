CROSS_COMPILE = riscv64-unknown-linux-gnu-
CC=$(CROSS_COMPILE)gcc

TARGET = pufs_test_demo
OBJS = sample_akcipher.c sample_hash.c sample_key.c sample_mac.c sample_pufs.c sample_skcipher.c

all:
	${CC} ${OBJS} -Wall -g -o ${TARGET}
	@echo "Compile done."
clean:
	@rm -f *.o ${TARGET}
	@echo "Clean done."
