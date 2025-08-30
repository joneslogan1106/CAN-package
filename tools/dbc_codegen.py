#!/usr/bin/env python3
"""
DBC Code Generator for CAN Processing Library

Generates C++ message structures and encoder/decoder functions from DBC files.
"""

import argparse
import sys
import os
from pathlib import Path

def parse_dbc_file(dbc_path):
    """Parse a DBC file and extract message definitions."""
    messages = []
    
    try:
        with open(dbc_path, 'r') as f:
            content = f.read()
            
        # Simple DBC parsing (in a real implementation, use cantools or similar)
        lines = content.split('\n')
        current_message = None
        
        for line in lines:
            line = line.strip()
            
            if line.startswith('BO_'):
                # Message definition: BO_ <ID> <Name>: <DLC> <Sender>
                parts = line.split()
                if len(parts) >= 4:
                    msg_id = int(parts[1])
                    msg_name = parts[2].rstrip(':')
                    msg_dlc = int(parts[3])
                    
                    current_message = {
                        'id': msg_id,
                        'name': msg_name,
                        'dlc': msg_dlc,
                        'signals': []
                    }
                    messages.append(current_message)
            
            elif line.startswith('SG_') and current_message:
                # Signal definition: SG_ <Name> : <StartBit>|<Length>@<Endian><Sign> (<Factor>,<Offset>) [<Min>|<Max>] "<Unit>" <Receivers>
                parts = line.split()
                if len(parts) >= 3:
                    signal_name = parts[1]
                    signal_def = parts[3]  # StartBit|Length@EndianSign
                    
                    # Parse signal definition (simplified)
                    if '|' in signal_def and '@' in signal_def:
                        bit_info, format_info = signal_def.split('@')
                        start_bit, length = map(int, bit_info.split('|'))
                        
                        signal = {
                            'name': signal_name,
                            'start_bit': start_bit,
                            'length': length,
                            'type': 'uint32_t' if length <= 32 else 'uint64_t'
                        }
                        current_message['signals'].append(signal)
        
    except Exception as e:
        print(f"Error parsing DBC file: {e}")
        return []
    
    return messages

def generate_message_header(message, output_dir):
    """Generate C++ header file for a message."""
    header_content = f'''#pragma once

#include <cstdint>
#include <chrono>

namespace can_core {{
namespace message_types {{

/**
 * {message['name']} message
 * Generated from DBC file
 * CAN ID: 0x{message['id']:03X}
 * DLC: {message['dlc']}
 */
struct {message['name']} {{
'''

    # Generate signal fields
    for signal in message['signals']:
        header_content += f"    {signal['type']} {signal['name'].lower()} = 0;\n"
    
    header_content += '''
    // Timestamp
    std::chrono::steady_clock::time_point timestamp;
    
    // Default constructor
    ''' + message['name'] + '''() : timestamp(std::chrono::steady_clock::now()) {}
    
    // Equality operator
    bool operator==(const ''' + message['name'] + '''& other) const {
        return '''

    # Generate equality comparison
    comparisons = []
    for signal in message['signals']:
        comparisons.append(f"{signal['name'].lower()} == other.{signal['name'].lower()}")
    
    header_content += ' &&\n               '.join(comparisons)
    header_content += ''';
    }
    
    bool operator!=(const ''' + message['name'] + '''& other) const {
        return !(*this == other);
    }
};

} // namespace message_types
} // namespace can_core'''

    # Write header file
    header_path = output_dir / f"{message['name'].lower()}.hpp"
    with open(header_path, 'w') as f:
        f.write(header_content)
    
    print(f"Generated: {header_path}")

def generate_decoder_cpp(messages, output_dir):
    """Generate decoder implementation file."""
    cpp_content = '''#include "generated_decoders.hpp"
#include <cstring>

namespace can_core {
namespace decoders {

'''

    for message in messages:
        cpp_content += f'''
std::optional<message_types::{message['name']}> decode_{message['name'].lower()}(const CANFrame& frame) {{
    if (frame.frame.can_id != 0x{message['id']:03X} || frame.frame.can_dlc < {message['dlc']}) {{
        return std::nullopt;
    }}
    
    message_types::{message['name']} msg;
    
    // Decode signals
'''
        
        for signal in message['signals']:
            # Simple byte extraction (real implementation would handle bit fields)
            byte_offset = signal['start_bit'] // 8
            cpp_content += f"    msg.{signal['name'].lower()} = frame.frame.data[{byte_offset}];\n"
        
        cpp_content += f'''
    return msg;
}}
'''

    cpp_content += '''
} // namespace decoders
} // namespace can_core'''

    # Write decoder file
    decoder_path = output_dir / "generated_decoders.cpp"
    with open(decoder_path, 'w') as f:
        f.write(cpp_content)
    
    print(f"Generated: {decoder_path}")

def main():
    parser = argparse.ArgumentParser(description='Generate C++ code from DBC files')
    parser.add_argument('dbc_file', help='Input DBC file path')
    parser.add_argument('-o', '--output', default='generated', help='Output directory')
    parser.add_argument('--message-types-dir', default='message_types', help='Message types subdirectory')
    
    args = parser.parse_args()
    
    if not os.path.exists(args.dbc_file):
        print(f"Error: DBC file '{args.dbc_file}' not found")
        return 1
    
    # Create output directories
    output_dir = Path(args.output)
    message_types_dir = output_dir / args.message_types_dir
    message_types_dir.mkdir(parents=True, exist_ok=True)
    
    # Parse DBC file
    print(f"Parsing DBC file: {args.dbc_file}")
    messages = parse_dbc_file(args.dbc_file)
    
    if not messages:
        print("No messages found in DBC file")
        return 1
    
    print(f"Found {len(messages)} messages")
    
    # Generate message headers
    for message in messages:
        generate_message_header(message, message_types_dir)
    
    # Generate decoders
    generate_decoder_cpp(messages, output_dir)
    
    print("Code generation completed successfully!")
    return 0

if __name__ == '__main__':
    sys.exit(main())