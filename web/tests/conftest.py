import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).parents[2]
sys.path.insert(0, str(ROOT / "web"))


@pytest.fixture(scope="session")
def client():
    from fastapi.testclient import TestClient
    from graph_flow_web.app import app

    with TestClient(app) as c:
        yield c
