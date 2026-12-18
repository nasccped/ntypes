CC?=gcc
CFLAGS:=-Wall -Wextra -Werror
INCLUDE_FLAGS=-I$(INCLUDE)
LINK_FLAGS=-L$(OUT) -Wl,-rpath,'$$ORIGIN'
SHARED_OBJ_FLAGS:=-fPIC -shared
DEPURATION_FLAG:=-g
SYMLINK:=ln -sf
FORCED_REMOVE:=rm -rf

ifdef DEBUG
	CFLAGS+=$(DEPURATION_FLAG)
endif

SRC:=./src
OUT:=./out
VERSIONS:=./versions
SO_PREFIX=$(OUT)/lib
TESTS:=./tests
TEST_SRCS:=$(wildcard $(TESTS)/*.c)
TEST_PREFIX:=$(OUT)/test-
TEST_EXES:=$(patsubst $(TESTS)/%.c,$(TEST_PREFIX)%,$(TEST_SRCS))

INCLUDE:=./include
LIB_NAMES:=$(notdir $(basename $(wildcard $(INCLUDE)/*.h)))
LIB_SOS:=$(foreach l,$(LIB_NAMES),$(SO_PREFIX)$(l).so)

BUILD_ENTRIES:=$(LIB_SOS)

default:
	@echo "Builds the project output such as shared objects, test executables, ..."
	@echo
	@echo "Common recipes:"
	@echo " - build: compiles library source(s) into shared object(s)"
	@echo " - tests: compiles tests sources into a out/test-<libname> executable"
	@echo " - clean: clean up all the generated outputs"

$(OUT):
	mkdir $@

$(SO_PREFIX)%.so: $(SRC)/%.c $(OUT)
	$(eval LIB_VERSION:=$(file < $(VERSIONS)/$*.txt))
	$(eval $(if $(LIB_VERSION),,$(error $(VERSIONS)/$*.txt is required but doesn't exists/is empty)))
	$(eval TAGGED_LIB:=$@.$(LIB_VERSION))
	$(CC) $(CFLAGS) $(SHARED_OBJ_FLAGS) $(INCLUDE_FLAGS) -DLIB_VERSION='"$(LIB_VERSION)"' -o $(TAGGED_LIB) $<
	$(SYMLINK) $(notdir $(TAGGED_LIB)) $@

build: $(BUILD_ENTRIES)

$(TEST_PREFIX)%: $(TESTS)/%.c $(OUT) $(BUILD_ENTRIES)
	$(CC) $(CFLAGS) $(INCLUDE_FLAGS) $(LINK_FLAGS) -o $@ $< -l$*

tests: $(TEST_EXES)

clean:
	$(FORCED_REMOVE) $(OUT)

.PHONY: default build tests clean
