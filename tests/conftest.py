import pytest
import requests
import uuid

BASE_URL = "http://127.0.0.1:8080"

@pytest.fixture(scope="session")
def base_url():
    return BASE_URL


@pytest.fixture
def api(base_url):
    return requests.Session()


@pytest.fixture
def registered_user(api, base_url):
    email = f"test_{uuid.uuid4().hex[:8]}@example.com"
    password = "TestPassword123!"

    response = api.post(
        f"{base_url}/api/auth/register",
        json={
            "email": email,
            "password": password,
            "first_name": "Test",
            "last_name": "User"
        }
    )

    assert response.status_code == 201

    return {
        "email": email,
        "password": password
    }



