# Tools CMakeLists.txt

# CAN Logger Tool
add_executable(can_logger can_logger.cpp)
target_link_libraries(can_logger can_processing_library)

# DBC Code Generator (Python script - no compilation needed)
# Just install the Python script
install(PROGRAMS dbc_codegen.py
    DESTINATION bin
    RENAME can_dbc_codegen
)

# YAML Validator (Python script - no compilation needed)
install(PROGRAMS validate_yaml.py
    DESTINATION bin
    RENAME can_validate_yaml
)

# Virtual CAN Setup Script
install(PROGRAMS setup_vcan.sh
    DESTINATION bin
    RENAME can_setup_vcan
)