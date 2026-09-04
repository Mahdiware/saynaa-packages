# Common Build Rules
.PHONY: build clean


# Main target
build: $(DIST_DIR)/lib$(PACKAGE_NAME).so


# Link shared library
$(DIST_DIR)/lib$(PACKAGE_NAME).so: $(OBJS) $(COMMON_OBJ)
	@mkdir -p $(dir $@)
	@echo "Linking $@"

	@if [ -n "$(CPP_OBJS)" ]; then \
		$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS); \
	else \
		$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS); \
	fi


# Compile C sources
$(PACKAGE_OBJ_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	@echo "Compiling C $<"
	@$(CC) $(CFLAGS) -c $< -o $@


# Compile C++ sources
$(PACKAGE_OBJ_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	@echo "Compiling C++ $<"
	@$(CXX) $(CXXFLAGS) -c $< -o $@


# Compile common C sources
$(ROOT_DIR)/common/obj/%.o: $(ROOT_DIR)/common/%.c
	@mkdir -p $(dir $@)
	@echo "Compiling common $<"
	@$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)
-include $(COMMON_DEPS)

# Clean
clean:
	@echo "Cleaning $(PACKAGE_NAME)..."
	@rm -rf $(PACKAGE_OBJ_DIR)
	@rm -f $(COMMON_OBJ)
	@rm -f $(DIST_DIR)/lib$(PACKAGE_NAME).so
	@echo "Cleaned $(PACKAGE_NAME)"