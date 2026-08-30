# Common Build Rules

.PHONY: build clean

# Main target for the package
build: $(DIST_DIR)/lib$(PACKAGE_NAME).so

# Link shared object
$(DIST_DIR)/$(PACKAGE_NAME).so: $(OBJS) $(COMMON_OBJ)
	@mkdir -p $(dir $@)
	@echo "Linking $@"
	@$(CC) $(LDFLAGS) -o $@ $^

# Compile package sources
$(PACKAGE_OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "Compiling $<"
	@$(CC) $(CFLAGS) -c $< -o $@

$(ROOT_DIR)/obj/common/%.o: $(ROOT_DIR)/common/%.c
	@mkdir -p $(dir $@)
	@echo "Compiling common $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(PACKAGE_OBJ_DIR)
	rm -rf $(COMMON_OBJ)
	rm -rf $(DIST_DIR)
	rm -rf $(BUILD)
	@echo "Cleaned all build artifacts"
