MAKE       := $(MAKE) -s
PROJECTS   := hello
CLEAN      := $(PROJECTS:=.clean)

.PHONY: all build clean

all: $(PROJECTS)

$(PROJECTS):
	@$(MAKE) -C packages/$@ build

clean: $(CLEAN)

%.clean:
	@$(MAKE) -C packages/$* clean
