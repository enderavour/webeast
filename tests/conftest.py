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
def test_product(api, base_url, test_category):
    payload = {
        "category_id": test_category["id"],
        "name": f"Test product {uuid.uuid4().hex[:8]}",
        "description": "Product for testing",
        "price": 100,
        "stock": 10
    }

    created = api.post(
        f"{base_url}/api/products",
        json=payload
    )

    assert created.status_code == 201, created.text

    response = api.get(f"{base_url}/api/products")
    assert response.status_code == 200

    products = response.json()

    product = next(
        (item for item in products if item["name"] == payload["name"]),
        None
    )

    assert product is not None 

    yield product

    api.delete(f"{base_url}/api/products/{product["id"]}")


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


@pytest.fixture
def test_category(api, base_url, auth_headers):
    payload = {
        "name": f"Test category {uuid.uuid4().hex[:8]}",
        "description": "Category for testing"
    }

    created = api.post(
        f"{base_url}/api/categories",
        json=payload
    )

    assert created.status_code in (200, 201), created.text

    response = api.get(f"{base_url}/api/categories")
    assert response.status_code == 200

    categories = response.json()

    category = next(
        (
            item for item in categories
            if item["name"] == payload["name"]
        ),
        None
    )

    assert category is not None

    yield category

    deleted = api.delete(
        f"{base_url}/api/categories/{category["id"]}",
        headers=auth_headers
    )

    print("CATEGORY DELETE:", deleted.status_code, deleted.text)
    assert deleted.status_code in (200, 204), deleted.text

    assert deleted.status_code in (200, 204)
