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


@pytest.fixture
def test_product(api, base_url, auth_headers):
    product_data = {
        "name": "Test Product",
        "description": "Product for automated testing",
        "price": 99,
        "stock": 10,
        "category_id": 1
    }

    response = api.post(
        f"{base_url}/api/products",
        json=product_data,
        headers=auth_headers
    )

    print(response.json())

    assert response.status_code == 201

    product = response.json()

    yield product

    #api.delete(
    #    f"{base_url}/api/products/{product["id"]}",
    #    headers=auth_headers
    #)



@pytest.fixture
def auth_headers(base_url):
    email = f"test_{uuid.uuid4().hex[:8]}@example.com"
    password = "user123456ab"

    body = {
        "email": email,
        "password": password,
        "first_name": "John",
        "last_name": "Doe"
    }

    registered = requests.post(
        f"{base_url}/api/auth/register",
        json=body
    )

    assert registered.status_code == 201, registered.text

    authenticated = requests.post(
        f"{base_url}/api/auth/login",
        json={
            "email": email,
            "password": password
        }
    )

    assert authenticated.status_code == 200, authenticated.text

    result = authenticated.json()

    return {
        "Authorization": f"{result['token_type']} {result['access_token']}"
    }