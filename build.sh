#!/bin/bash

# CAN Processing Library Build Script

set -e

# Default values
BUILD_TYPE="Release"
BUILD_DIR="build"
INSTALL_PREFIX="/usr/local"
BUILD_ROS2="OFF"
BUILD_TESTS="ON"
BUILD_TOOLS="ON"
CLEAN_BUILD=false
RUN_TESTS=false
VERBOSE=false

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_usage() {
    echo "Usage: $0 [options]"
    echo ""
    echo "Options:"
    echo "  -t, --type TYPE        Build type: Debug, Release, RelWithDebInfo (default: Release)"
    echo "  -d, --dir DIR          Build directory (default: build)"
    echo "  -p, --prefix PREFIX    Install prefix (default: /usr/local)"
    echo "  --ros2                 Enable ROS2 support"
    echo "  --no-tests             Disable building tests"
    echo "  --no-tools             Disable building tools"
    echo "  -c, --clean            Clean build directory first"
    echo "  -r, --run-tests        Run tests after building"
    echo "  -v, --verbose          Verbose build output"
    echo "  -h, --help             Show this help"
    echo ""
    echo "Examples:"
    echo "  $0                     # Standard release build"
    echo "  $0 -t Debug -c         # Clean debug build"
    echo "  $0 --ros2 -r           # ROS2 build with tests"
}

log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

check_dependencies() {
    log_info "Checking dependencies..."
    
    # Check for required tools
    local missing_deps=()
    
    if ! command -v cmake &> /dev/null; then
        missing_deps+=("cmake")
    fi
    
    if ! command -v make &> /dev/null && ! command -v ninja &> /dev/null; then
        missing_deps+=("make or ninja")
    fi
    
    if ! command -v g++ &> /dev/null && ! command -v clang++ &> /dev/null; then
        missing_deps+=("g++ or clang++")
    fi
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        log_error "Missing dependencies: ${missing_deps[*]}"
        echo "Please install the missing dependencies and try again."
        exit 1
    fi
    
    # Check CMake version
    local cmake_version=$(cmake --version | head -n1 | cut -d' ' -f3)
    local required_version="3.16"
    
    if ! printf '%s\n%s\n' "$required_version" "$cmake_version" | sort -V -C; then
        log_error "CMake version $cmake_version is too old. Required: $required_version+"
        exit 1
    fi
    
    log_success "All dependencies satisfied"
}

setup_build_directory() {
    if [ "$CLEAN_BUILD" = true ] && [ -d "$BUILD_DIR" ]; then
        log_info "Cleaning build directory: $BUILD_DIR"
        rm -rf "$BUILD_DIR"
    fi
    
    if [ ! -d "$BUILD_DIR" ]; then
        log_info "Creating build directory: $BUILD_DIR"
        mkdir -p "$BUILD_DIR"
    fi
}

configure_cmake() {
    log_info "Configuring CMake..."
    
    local cmake_args=(
        "-DCMAKE_BUILD_TYPE=$BUILD_TYPE"
        "-DCMAKE_INSTALL_PREFIX=$INSTALL_PREFIX"
        "-DBUILD_ROS2=$BUILD_ROS2"
        "-DBUILD_TESTS=$BUILD_TESTS"
        "-DBUILD_TOOLS=$BUILD_TOOLS"
    )
    
    if [ "$VERBOSE" = true ]; then
        cmake_args+=("-DCMAKE_VERBOSE_MAKEFILE=ON")
    fi
    
    cd "$BUILD_DIR"
    
    if ! cmake "${cmake_args[@]}" ..; then
        log_error "CMake configuration failed"
        exit 1
    fi
    
    log_success "CMake configuration completed"
}

build_project() {
    log_info "Building project..."
    
    local build_args=()
    
    if [ "$VERBOSE" = true ]; then
        build_args+=("VERBOSE=1")
    fi
    
    # Determine number of parallel jobs
    local num_jobs=$(nproc 2>/dev/null || echo 4)
    
    if ! make -j"$num_jobs" "${build_args[@]}"; then
        log_error "Build failed"
        exit 1
    fi
    
    log_success "Build completed successfully"
}

run_tests() {
    if [ "$BUILD_TESTS" = "ON" ] && [ "$RUN_TESTS" = true ]; then
        log_info "Running tests..."
        
        if ! ctest --output-on-failure; then
            log_error "Some tests failed"
            exit 1
        fi
        
        log_success "All tests passed"
    fi
}

print_summary() {
    echo ""
    echo "=========================================="
    echo "           Build Summary"
    echo "=========================================="
    echo "Build Type:      $BUILD_TYPE"
    echo "Build Directory: $BUILD_DIR"
    echo "Install Prefix:  $INSTALL_PREFIX"
    echo "ROS2 Support:    $BUILD_ROS2"
    echo "Tests:           $BUILD_TESTS"
    echo "Tools:           $BUILD_TOOLS"
    echo ""
    
    if [ -f "$BUILD_DIR/examples/basic_can_example" ]; then
        echo "Example executable: $BUILD_DIR/examples/basic_can_example"
    fi
    
    if [ -f "$BUILD_DIR/tools/can_logger" ]; then
        echo "CAN Logger:         $BUILD_DIR/tools/can_logger"
    fi
    
    echo ""
    echo "To install: cd $BUILD_DIR && sudo make install"
    echo "To test:    cd $BUILD_DIR && ctest"
    echo ""
}

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -t|--type)
            BUILD_TYPE="$2"
            shift 2
            ;;
        -d|--dir)
            BUILD_DIR="$2"
            shift 2
            ;;
        -p|--prefix)
            INSTALL_PREFIX="$2"
            shift 2
            ;;
        --ros2)
            BUILD_ROS2="ON"
            shift
            ;;
        --no-tests)
            BUILD_TESTS="OFF"
            shift
            ;;
        --no-tools)
            BUILD_TOOLS="OFF"
            shift
            ;;
        -c|--clean)
            CLEAN_BUILD=true
            shift
            ;;
        -r|--run-tests)
            RUN_TESTS=true
            shift
            ;;
        -v|--verbose)
            VERBOSE=true
            shift
            ;;
        -h|--help)
            print_usage
            exit 0
            ;;
        *)
            log_error "Unknown option: $1"
            print_usage
            exit 1
            ;;
    esac
done

# Validate build type
case $BUILD_TYPE in
    Debug|Release|RelWithDebInfo|MinSizeRel)
        ;;
    *)
        log_error "Invalid build type: $BUILD_TYPE"
        echo "Valid types: Debug, Release, RelWithDebInfo, MinSizeRel"
        exit 1
        ;;
esac

# Main build process
log_info "Starting CAN Processing Library build..."
log_info "Build configuration: $BUILD_TYPE"

check_dependencies
setup_build_directory
configure_cmake
build_project
run_tests
print_summary

log_success "Build process completed successfully!"