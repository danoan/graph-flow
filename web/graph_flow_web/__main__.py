import argparse

import uvicorn


def main() -> None:
    parser = argparse.ArgumentParser(prog="graph_flow_web")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8000)
    arguments = parser.parse_args()
    uvicorn.run("graph_flow_web.app:app", host=arguments.host, port=arguments.port)


if __name__ == "__main__":
    main()
