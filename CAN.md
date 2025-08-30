# Overview of CAN
**Project Purpose**: Build a repository contains code and resources for working with Controller Area Network (CAN) protocols and applications. The Controller Area Network bus or CAN bus is a vehicle bus standard designed to enable efficient communication primarily between electronic control units (ECUs). 

**Core Features**:
- CAN bus communication utilities
- Example projects and sample code
- Documentation and usage guides

**Success Criteria**:
- CAN frames can be received and sent
- Implementation of SOCKETCAN using C++
- Simulation of a virtual CAN using C++

# Technical Architecture
**APIs**: The CAN API for C++(Like can.h)
## SocketCAN API 
Here is an example of using SocketCAN API to send and receive CAN frames in C++:

```cpp
// Essential includes for SocketCAN and Linux networking
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>

int main() {
    int sockfd; // Socket file descriptor
    struct sockaddr_can addr;
    struct ifreq ifr; // Interface request structure
    struct can_frame frame;

    // 1. CREATE A CAN RAW SOCKET
    // PF_CAN: Protocol Family CAN.
    // SOCK_RAW: Provides access to raw CAN frames.
    // CAN_RAW: The protocol within the PF_CAN family.
    sockfd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (sockfd < 0) {
        std::perror("Error creating CAN socket");
        return 1;
    }

    // 2. SPECIFY THE CAN INTERFACE TO BIND TO (e.g., "can0")
    std::strcpy(ifr.ifr_name, "can0"); // Use "vcan0" for virtual CAN for testing
    // Get the interface index from the name
    ioctl(sockfd, SIOCGIFINDEX, &ifr);

    // 3. BIND THE SOCKET TO THE CAN INTERFACE
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(sockfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        std::perror("Error binding socket to interface");
        close(sockfd);
        return 1;
    }

    // 4. PREPARE A CAN FRAME FOR TRANSMISSION
    frame.can_id = 0x123; // Standard 11-bit identifier
    frame.can_id |= CAN_EFF_FLAG; // Uncomment this line to use a 29-bit extended ID
    frame.can_dlc = 4;    // Data Length: 4 bytes
    frame.data[0] = 0xDE;
    frame.data[1] = 0xAD;
    frame.data[2] = 0xBE;
    frame.data[3] = 0xEF;

    // 5. SEND THE FRAME
    int bytes_sent = write(sockfd, &frame, sizeof(struct can_frame));
    if (bytes_sent < 0) {
        std::perror("Error sending CAN frame");
    } else {
        std::cout << "Frame sent successfully!" << std::endl;
    }

    // 6. SET UP A LOOP TO RECEIVE INCOMING FRAMES (Non-blocking example)
    fd_set readSet;
    struct timeval timeout;

    while (true) {
        FD_ZERO(&readSet);
        FD_SET(sockfd, &readSet);
        timeout.tv_sec = 2; // 2 second timeout
        timeout.tv_usec = 0;

        // Wait for the socket to become readable
        int ret = select(sockfd + 1, &readSet, nullptr, nullptr, &timeout);
        if (ret < 0) {
            std::perror("Select error");
            break;
        } else if (ret == 0) {
            std::cout << "Timeout waiting for data." << std::endl;
            // Continue or break based on application needs
            continue;
        }

        // If data is available, read the frame
        if (FD_ISSET(sockfd, &readSet)) {
            int bytes_read = read(sockfd, &frame, sizeof(struct can_frame));
            if (bytes_read < 0) {
                std::perror("Error reading CAN frame");
                break;
            }

            // PROCESS THE RECEIVED FRAME
            std::printf("Received frame: ID=0x%03X, DLC=%d, Data=",
                        frame.can_id & CAN_EFF_MASK, // Mask off control flags
                        frame.can_dlc);
            for (int i = 0; i < frame.can_dlc; i++) {
                std::printf("%02X ", frame.data[i]);
            }
            std::printf("\n");

            // Application-specific logic here (e.g., parsing, triggering actions)
            // if (frame.can_id == 0x456) { ... }
        }
    }

    // 7. CLEANUP
    close(sockfd);
    return 0;
}
```
# File Structure
## CAN Processing Library — Project File Structure
Project Root Structure
```
can_processing_library/
├── include/
│   ├── can_core/
│   │   ├── can_router.hpp
│   │   ├── can_client.hpp
│   │   ├── can_mirror.hpp
│   │   ├── ic_protocol.hpp
│   │   ├── decoded_message.hpp
│   │   ├── socket_config.hpp
│   │   ├── epoll_event_loop.hpp
│   │   └── socket_can.hpp
│   └── can_protocols/
│       ├── canopen_protocol.hpp
│       ├── ctre_protocol.hpp
│       └── internal_protocol.hpp
├── src/
│   ├── can_core/
│   │   ├── can_router.cpp
│   │   ├── can_client.cpp
│   │   ├── can_mirror.cpp
│   │   ├── socket_config.cpp
│   │   ├── epoll_event_loop.cpp
│   │   └── socket_can.cpp
│   └── can_protocols/
│       ├── canopen_protocol.cpp
│       ├── ctre_protocol.cpp
│       └── internal_protocol.cpp
├── generated/
│   ├── decoded_message_variant.hpp
│   ├── message_types/
│   │   ├── motor_status.hpp
│   │   ├── encoder_data.hpp
│   │   └── ...
│   ├── encoders/
│   │   └── ...
│   └── decoders/
│       └── ...
├── config/
│   ├── can_socket.yaml
│   └── protocol_map.yaml
├── tools/
│   ├── dbc_codegen.py
│   ├── validate_yaml.py
│   └── can_logger.cpp
├── test/
│   ├── test_can_router.cpp
│   ├── test_decoders.cpp
│   ├── test_protocol_registration.cpp
│   └── ...
├── CMakeLists.txt
├── package.xml
└── README.md
```

🔍 Key Module Breakdown

include/can_core/
Core interfaces and reusable infrastructure:
- can_router.hpp: Frame dispatch, handler management.
- can_client.hpp: Integrator-facing interface (for ros2_control, etc.).
- can_mirror.hpp: Optional state tracker for polling consumers.
- ic_protocol.hpp: Abstract base for protocol plugins.
- decoded_message.hpp: Declares DecodedMessage as std::variant<...>.
- socket_config.hpp: Socket configuration structure.
- epoll_event_loop.hpp: Low-level epoll event wrapper.
- socket_can.hpp: Socket I/O interface with CAN sockets.

include/can_protocols/
Protocol-specific encoder/decoder definitions (manually authored or codegen):
- canopen_protocol.hpp
- ctre_protocol.hpp
- internal_protocol.hpp

generated/
Auto-generated from DBC files:
- Struct definitions (message_types/)
- Encoders/decoders per message type
- Union variant DecodedMessage

tools/
Dev-time utilities:
- dbc_codegen.py: Generates message types and decoder/encoder logic from DBC.
- validate_yaml.py: Ensures config YAMLs match expectations.
- can_logger.cpp: Standalone node for logging/visualizing traffic.

test/
Unit and integration tests (likely GTest-based):
- Frame decoding/encoding
- Handler registration
- Epoll behavior
- Protocol swapping error conditions

Build and Integration Notes
- Headers follow dual-layer namespace layout: can_core::* and can_protocols::*.
- can_client.hpp should be agnostic to ROS2 but includes hooks for ros2_control compatibility.
- CMakeLists.txt should support both:
  - ROS2 package builds
  - Standalone builds (via BUILD_ROS2 flag)
- All public headers go under include/, none in src/
# Documentation
## Function Document Template
// === [Function Name] ===

/// Prototype:
[Full function signature]

// Purpose:
// A concise, one-sentence summary of what this function does and when to use it.

/*
Usage Context:
- Where and when this function should be called, e.g., during `on_configure()`, in a `read()` loop, etc.
- Real-time safety: Yes/No. Inline execution: Yes/No.
- Thread safety: Single-threaded only / internally synchronized / caller must guard.

Parameters:
- [type] [name]: Description of what this parameter represents.
    - Units or format if applicable.
    - Valid ranges or constraints.
- [type] [name]: ...
[Repeat for all parameters]

Return Value:
- [type]: Description of what this function returns.
    - Meaning of true/false, error codes, or value semantics.

Side Effects:
- Does it modify internal state? Trigger callbacks? Transmit on the CAN bus? Allocate memory?

Preconditions / Assumptions:
- What system state must be established before calling this function?
    - e.g., Protocol must be registered
    - Socket must be open
    - YAML config must be loaded

Failure Behavior:
- How does it fail?
    - Returns false? Throws exception? Logs warning? Crashes via assert?
- How should failure be handled by caller?

Design Intent:
- What this function was designed to accomplish.
- What it should not be used for.

Runtime Instrumentation:
- Are metrics updated internally? (e.g., number of frames processed, latency stats)

Extensibility & Constraints:
- Is this a template? Is it intended to be overridden or inherited from?
- Any important constraints on call order, instantiation, or registration.

Example Usage:
```cpp
[Short real-world code snippet demonstrating best-practice usage.]
```
## Prompting Procedure Checklist
Prompting Procedure Checklist for Function Documentation Workflow

STEP 1: Setup and Structure
---------------------------
1. Attach Reference Files:
   - CAN Architecture.pdf — for system design and function semantics
   - function_doc_template.txt — for standardized function structure

2. Restate the Context:
   > This file contains a messy project workflow. We will work through it together to clean it up. Do not edit the canvas unless explicitly instructed.

STEP 2: Prompt Template for Each Function
-----------------------------------------
Use this template:

---
FUNCTION DOCUMENTATION STEP [n]

Carefully examine the attached documents. In my next prompt, I will ask you to fill in accurate information for the following function:
```
<function prototype here>
```
For now, synthesize the relevant information and organize it in the main chat. Structure your response as a downloadable .txt file pull request, ready for my review. You must include:
- Function signature
- Purpose
- Usage context
- Parameters
- Return value
- Side effects
- Preconditions
- Failure behavior (mark as noexcept if error handling is deferred)
- Design intent
- Runtime instrumentation
- Extensibility & constraints
- Example usage
- Any clarifying questions

Do not edit the canvas. Wait for my approval.
---

If Approved:
-------------
Once I reply with:
> Your pull request has been accepted. You have my explicit permission to push to the canvas.

You may then insert your formatted documentation into the canvas.

STEP 3: Post-Approval Behavior
------------------------------
1. Insert into canvas using the structure provided.
2. Avoid emojis, filler, or nontechnical language.
3. Maintain formatting and section consistency.

Style and Content Preferences
-----------------------------
- Use exact language from source docs when possible.
- Avoid emojis, filler, or nontechnical language.
- Maintain formatting and section consistency.
- Mark functions noexcept unless stated otherwise.
- Include all fields from the template, even if values are "None."
- Provide all pull requests as downloadable .txt files before pushing.
- Process one function at a time — no batching.

Optional Extension
------------------
This format is reusable across any modular library or API documentation process.
You may substitute different architecture files or middleware, as needed.