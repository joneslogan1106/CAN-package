#!/usr/bin/env python3
"""
YAML Configuration Validator for CAN Processing Library

Validates YAML configuration files against expected schemas.
"""

import argparse
import sys
import yaml
from pathlib import Path

def validate_socket_config(config):
    """Validate socket configuration section."""
    errors = []
    
    if 'socket' not in config:
        errors.append("Missing 'socket' section")
        return errors
    
    socket_config = config['socket']
    
    # Required fields
    required_fields = ['interface_name']
    for field in required_fields:
        if field not in socket_config:
            errors.append(f"Missing required socket field: {field}")
    
    # Validate interface name
    if 'interface_name' in socket_config:
        interface = socket_config['interface_name']
        if not isinstance(interface, str) or not interface:
            errors.append("interface_name must be a non-empty string")
    
    # Validate timeout
    if 'receive_timeout_ms' in socket_config:
        timeout = socket_config['receive_timeout_ms']
        if not isinstance(timeout, int) or timeout <= 0:
            errors.append("receive_timeout_ms must be a positive integer")
    
    # Validate boolean fields
    bool_fields = ['loopback', 'recv_own_msgs', 'enable_canfd', 'enable_timestamps']
    for field in bool_fields:
        if field in socket_config and not isinstance(socket_config[field], bool):
            errors.append(f"{field} must be a boolean value")
    
    # Validate buffer size
    if 'socket_buffer_size' in socket_config:
        buffer_size = socket_config['socket_buffer_size']
        if not isinstance(buffer_size, int) or buffer_size <= 0:
            errors.append("socket_buffer_size must be a positive integer")
    
    return errors

def validate_protocol_config(config):
    """Validate protocols configuration section."""
    errors = []
    
    if 'protocols' not in config:
        errors.append("Missing 'protocols' section")
        return errors
    
    protocols = config['protocols']
    if not isinstance(protocols, list):
        errors.append("protocols must be a list")
        return errors
    
    valid_protocol_types = ['CANopen', 'CTRE', 'Internal']
    
    for i, protocol in enumerate(protocols):
        if not isinstance(protocol, dict):
            errors.append(f"Protocol {i} must be a dictionary")
            continue
        
        # Required fields
        required_fields = ['name', 'type', 'enabled']
        for field in required_fields:
            if field not in protocol:
                errors.append(f"Protocol {i}: Missing required field '{field}'")
        
        # Validate protocol type
        if 'type' in protocol:
            if protocol['type'] not in valid_protocol_types:
                errors.append(f"Protocol {i}: Invalid type '{protocol['type']}'. "
                            f"Valid types: {valid_protocol_types}")
        
        # Validate enabled flag
        if 'enabled' in protocol and not isinstance(protocol['enabled'], bool):
            errors.append(f"Protocol {i}: 'enabled' must be a boolean")
        
        # Validate protocol-specific config
        if 'config' in protocol:
            protocol_config = protocol['config']
            protocol_type = protocol.get('type', '')
            
            if protocol_type == 'CANopen':
                errors.extend(validate_canopen_config(protocol_config, i))
            elif protocol_type == 'CTRE':
                errors.extend(validate_ctre_config(protocol_config, i))
            elif protocol_type == 'Internal':
                errors.extend(validate_internal_config(protocol_config, i))
    
    return errors

def validate_canopen_config(config, protocol_index):
    """Validate CANopen protocol configuration."""
    errors = []
    
    # Validate node_id
    if 'node_id' in config:
        node_id = config['node_id']
        if not isinstance(node_id, int) or node_id < 1 or node_id > 127:
            errors.append(f"Protocol {protocol_index}: CANopen node_id must be between 1 and 127")
    
    # Validate boolean flags
    bool_fields = ['enable_pdo', 'enable_sdo', 'enable_nmt', 'enable_heartbeat']
    for field in bool_fields:
        if field in config and not isinstance(config[field], bool):
            errors.append(f"Protocol {protocol_index}: CANopen {field} must be a boolean")
    
    return errors

def validate_ctre_config(config, protocol_index):
    """Validate CTRE protocol configuration."""
    errors = []
    
    # Validate device_ids
    if 'device_ids' in config:
        device_ids = config['device_ids']
        if not isinstance(device_ids, list):
            errors.append(f"Protocol {protocol_index}: CTRE device_ids must be a list")
        else:
            for i, device_id in enumerate(device_ids):
                if not isinstance(device_id, int) or device_id < 0 or device_id > 63:
                    errors.append(f"Protocol {protocol_index}: CTRE device_id {i} must be between 0 and 63")
    
    # Validate boolean flags
    bool_fields = ['enable_status_frames', 'enable_control_frames']
    for field in bool_fields:
        if field in config and not isinstance(config[field], bool):
            errors.append(f"Protocol {protocol_index}: CTRE {field} must be a boolean")
    
    # Validate status frame period
    if 'status_frame_period_ms' in config:
        period = config['status_frame_period_ms']
        if not isinstance(period, int) or period <= 0:
            errors.append(f"Protocol {protocol_index}: CTRE status_frame_period_ms must be a positive integer")
    
    return errors

def validate_internal_config(config, protocol_index):
    """Validate Internal protocol configuration."""
    errors = []
    
    # Validate handled_ids
    if 'handled_ids' in config:
        handled_ids = config['handled_ids']
        if not isinstance(handled_ids, list):
            errors.append(f"Protocol {protocol_index}: Internal handled_ids must be a list")
        else:
            for i, can_id in enumerate(handled_ids):
                if not isinstance(can_id, int) or can_id < 0 or can_id > 0x7FF:
                    errors.append(f"Protocol {protocol_index}: Internal CAN ID {i} must be between 0 and 0x7FF")
    
    # Validate boolean flags
    if 'use_extended_ids' in config and not isinstance(config['use_extended_ids'], bool):
        errors.append(f"Protocol {protocol_index}: Internal use_extended_ids must be a boolean")
    
    # Validate base_id
    if 'base_id' in config:
        base_id = config['base_id']
        if not isinstance(base_id, int) or base_id < 0:
            errors.append(f"Protocol {protocol_index}: Internal base_id must be a non-negative integer")
    
    # Validate node_id
    if 'node_id' in config:
        node_id = config['node_id']
        if not isinstance(node_id, int) or node_id < 0 or node_id > 255:
            errors.append(f"Protocol {protocol_index}: Internal node_id must be between 0 and 255")
    
    return errors

def validate_mirror_config(config):
    """Validate mirror configuration section."""
    errors = []
    
    if 'mirror' in config:
        mirror_config = config['mirror']
        if not isinstance(mirror_config, dict):
            errors.append("mirror section must be a dictionary")
            return errors
        
        if 'enabled' in mirror_config and not isinstance(mirror_config['enabled'], bool):
            errors.append("mirror.enabled must be a boolean")
    
    return errors

def validate_logging_config(config):
    """Validate logging configuration section."""
    errors = []
    
    if 'logging' in config:
        logging_config = config['logging']
        if not isinstance(logging_config, dict):
            errors.append("logging section must be a dictionary")
            return errors
        
        # Validate log level
        if 'level' in logging_config:
            level = logging_config['level']
            valid_levels = ['DEBUG', 'INFO', 'WARN', 'ERROR']
            if level not in valid_levels:
                errors.append(f"logging.level must be one of: {valid_levels}")
        
        # Validate boolean flags
        bool_fields = ['log_raw_frames', 'log_decoded_messages']
        for field in bool_fields:
            if field in logging_config and not isinstance(logging_config[field], bool):
                errors.append(f"logging.{field} must be a boolean")
    
    return errors

def validate_config_file(config_path):
    """Validate a complete configuration file."""
    try:
        with open(config_path, 'r') as f:
            config = yaml.safe_load(f)
    except yaml.YAMLError as e:
        return [f"YAML parsing error: {e}"]
    except Exception as e:
        return [f"Error reading file: {e}"]
    
    if not isinstance(config, dict):
        return ["Configuration must be a dictionary"]
    
    errors = []
    
    # Validate each section
    errors.extend(validate_socket_config(config))
    errors.extend(validate_protocol_config(config))
    errors.extend(validate_mirror_config(config))
    errors.extend(validate_logging_config(config))
    
    return errors

def main():
    parser = argparse.ArgumentParser(description='Validate CAN configuration YAML files')
    parser.add_argument('config_file', help='YAML configuration file to validate')
    parser.add_argument('-v', '--verbose', action='store_true', help='Verbose output')
    
    args = parser.parse_args()
    
    if not Path(args.config_file).exists():
        print(f"Error: Configuration file '{args.config_file}' not found")
        return 1
    
    print(f"Validating configuration file: {args.config_file}")
    
    errors = validate_config_file(args.config_file)
    
    if errors:
        print(f"\nValidation failed with {len(errors)} error(s):")
        for error in errors:
            print(f"  - {error}")
        return 1
    else:
        print("✓ Configuration file is valid!")
        return 0

if __name__ == '__main__':
    sys.exit(main())