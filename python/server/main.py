#!/usr/bin/env python3
"""Authentication server main entry point"""

import argparse
from auth_server import AuthServer


def main():
    parser = argparse.ArgumentParser(description='ZKP Authentication Server')
    parser.add_argument('--port', type=int, default=8080,
                        help='Server port (default: 8080)')
    parser.add_argument('--db', type=str, default='users.db',
                        help='Database path (default: users.db)')
    parser.add_argument('--bits', type=int, choices=[2048, 4096], default=2048,
                        help='Parameter size in bits (2048 or 4096, default: 2048)')
    parser.add_argument('--params-mode', type=str, choices=['predefined', 'generate'], default='predefined',
                        help='Use predefined parameters or generate at startup (default: predefined)')

    args = parser.parse_args()

    try:
        server = AuthServer(args.db, args.port, None, args.bits, args.params_mode)
        server.start()
    except KeyboardInterrupt:
        print("\nServer stopped")
    except Exception as e:
        print(f"Error: {e}")
        return 1

    return 0


if __name__ == '__main__':
    exit(main())
