MAKE := $(MAKE) -s

PROJECTS_DIR := projects
PROJECTS := $(patsubst $(PROJECTS_DIR)/%,%,$(wildcard $(PROJECTS_DIR)/*/))

.PHONY: all build clean $(PROJECTS)

all: build

build: $(PROJECTS)

$(PROJECTS):
	@echo "==> Building project: $@"
	@$(MAKE) -C $(PROJECTS_DIR)/$@ build

clean:
	@for project in $(PROJECTS); do \
		echo "==> Cleaning project: $$project"; \
		$(MAKE) -C $(PROJECTS_DIR)/$$project clean; \
	done
	@rm -rf dist
	@echo "Cleaned all projects"