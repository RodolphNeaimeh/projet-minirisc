.PHONY: all
all:
	$(MAKE) -C minirisc
	$(MAKE) -C asm_test_1
	$(MAKE) -C c_test_1
	$(MAKE) -C gold_vm
