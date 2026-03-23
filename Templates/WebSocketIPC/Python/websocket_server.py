#!/usr/bin/env python3
"""
WebSocket Server Template for Unreal Engine 5 Plugin

This is a simple WebSocket server that receives messages from UE5 and sends responses back.
Run this script before clicking the toolbar button in UE5.

Usage:
    python websocket_server.py

The server listens on the address and port configured in UE5 Project Settings:
    Edit > Project Settings > Plugins > PLUGIN_NAME
"""

import asyncio
import json
import logging
from datetime import datetime

try:
    import websockets
except ImportError:
    print("ERROR: websockets library not found.")
    print("Please install it using: pip install websockets")
    exit(1)

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

# Server configuration (should match UE5 settings)
HOST = "127.0.0.1"
PORT = 8765


class WebSocketServer:
    """WebSocket server that handles connections from UE5"""
    
    def __init__(self, host: str = HOST, port: int = PORT):
        self.host = host
        self.port = port
        self.clients = set()
    
    async def handle_client(self, websocket, path):
        """Handle a single client connection"""
        client_id = id(websocket)
        self.clients.add(websocket)
        logger.info(f"Client connected: {client_id} (Total clients: {len(self.clients)})")
        
        # Send welcome message
        welcome_msg = {
            "status": "success",
            "message": f"Connected to Python WebSocket Server! Client ID: {client_id}",
            "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        }
        await websocket.send(json.dumps(welcome_msg))
        
        try:
            async for message in websocket:
                await self.process_message(websocket, message)
        except websockets.exceptions.ConnectionClosed as e:
            logger.info(f"Client {client_id} disconnected: {e}")
        except Exception as e:
            logger.error(f"Error handling client {client_id}: {e}")
        finally:
            self.clients.discard(websocket)
            logger.info(f"Client {client_id} removed (Total clients: {len(self.clients)})")
    
    async def process_message(self, websocket, message: str):
        """Process incoming message from UE5"""
        logger.info(f"Received message: {message[:200]}..." if len(message) > 200 else f"Received message: {message}")
        
        try:
            # Parse JSON message
            data = json.loads(message)
            command = data.get("command", "unknown")
            
            # Handle different commands
            response = await self.handle_command(command, data)
            
        except json.JSONDecodeError:
            # Not JSON, treat as raw message
            response = {
                "status": "success",
                "message": f"Echo: {message}",
                "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            }
        except Exception as e:
            response = {
                "status": "error",
                "message": f"Error processing message: {str(e)}",
                "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            }
        
        # Send response
        response_json = json.dumps(response)
        await websocket.send(response_json)
        logger.info(f"Sent response: {response_json[:200]}..." if len(response_json) > 200 else f"Sent response: {response_json}")
    
    async def handle_command(self, command: str, data: dict) -> dict:
        """Handle specific commands from UE5"""
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        
        if command == "echo":
            # Echo command - return the message back
            msg = data.get("message", "No message provided")
            return {
                "status": "success",
                "message": f"Python Server received your message: '{msg}'",
                "original_message": msg,
                "command": command,
                "timestamp": timestamp
            }
        
        elif command == "ping":
            # Ping command - simple connectivity test
            return {
                "status": "success",
                "message": "pong",
                "command": command,
                "timestamp": timestamp
            }
        
        elif command == "time":
            # Time command - return server time
            return {
                "status": "success",
                "message": f"Server time: {timestamp}",
                "command": command,
                "timestamp": timestamp
            }
        
        elif command == "info":
            # Info command - return server information
            return {
                "status": "success",
                "message": "WebSocket IPC Server v1.0",
                "command": command,
                "host": self.host,
                "port": self.port,
                "connected_clients": len(self.clients),
                "timestamp": timestamp
            }
        
        elif command == "process":
            # Process command - placeholder for custom processing
            # You can add your own processing logic here
            input_data = data.get("data", "")
            
            # Example: Simple processing (uppercase the input)
            processed = input_data.upper() if input_data else "No data to process"
            
            return {
                "status": "success",
                "message": f"Processed data: {processed}",
                "command": command,
                "original_data": input_data,
                "processed_data": processed,
                "timestamp": timestamp
            }
        
        else:
            # Unknown command
            return {
                "status": "success",
                "message": f"Unknown command '{command}'. Available commands: echo, ping, time, info, process",
                "command": command,
                "timestamp": timestamp
            }
    
    async def start(self):
        """Start the WebSocket server"""
        logger.info(f"Starting WebSocket server on ws://{self.host}:{self.port}")
        logger.info("Press Ctrl+C to stop the server")
        logger.info("-" * 50)
        
        async with websockets.serve(
            self.handle_client,
            self.host,
            self.port,
            ping_interval=20,
            ping_timeout=30,
            max_size=10 * 1024 * 1024,  # 10MB max message size
        ):
            await asyncio.Future()  # Run forever


def main():
    """Main entry point"""
    print("=" * 50)
    print("  WebSocket IPC Server for UE5")
    print("=" * 50)
    print(f"\n  Listening on: ws://{HOST}:{PORT}")
    print(f"\n  Make sure this matches your UE5 settings:")
    print(f"  Edit > Project Settings > Plugins > PLUGIN_NAME")
    print("\n" + "=" * 50 + "\n")
    
    server = WebSocketServer(HOST, PORT)
    
    try:
        asyncio.run(server.start())
    except KeyboardInterrupt:
        logger.info("Server stopped by user")
    except Exception as e:
        logger.error(f"Server error: {e}")


if __name__ == "__main__":
    main()
