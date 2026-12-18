import pytest 
import uuid

def test_get_products(api, base_url):
    response = api.get(f"{base_url}/api/products")

    assert response.status_code == 200

    data = response.json()
    assert isinstance(data, list)


def test_get_products_by_id(api, base_url, test_product):
    response = api.get(
        f"{base_url}/api/products/{test_product['id']}"
    )

    assert response.status_code == 200

    data = response.json()

    assert data["id"] == test_product["id"]
    assert data["name"] == test_product["name"]
    assert data["category_id"] == test_product["category_id"]
    assert data["price"] == test_product["price"]
    assert data["stock"] == test_product["stock"]


def test_create_product(api, base_url, test_category):
    payload = {
        "category_id": test_category["id"],
        "name": f"Created product f{uuid.uuid4().hex[:8]}",
        "description": "Product created during testing",
        "price": 150,
        "stock": 20
    }

    response = api.post(
        f"{base_url}/api/products",
        json=payload
    )

    assert response.status_code == 201

    products_response = api.get(f"{base_url}/api/products")

    assert products_response.status_code == 200

    products = products_response.json()

    created_product = next(
        (product for product in products 
            if product["name"] == payload["name"]),
        None
    )

    assert created_product is not None 

    delete_response = api.delete(
        f"{base_url}/api/products/{created_product['id']}"
    )

    print(delete_response.json())

    assert delete_response.status_code in (200, 204)


def test_update_product(api, base_url, test_product):
    payload = {
        "category_id": test_product["category_id"],
        "name": "Updated test product",
        "description": "Updated description",
        "price": 250,
        "stock": 30
    }

    response = api.put(
        f"{base_url}/api/products/{test_product['id']}",
        json=payload
    )

    assert response.status_code == 200

    updated_response = api.get(
        f"{base_url}/api/products/{test_product['id']}"
    )

    assert updated_response.status_code == 200

    data = updated_response.json()

    assert data["id"] == test_product["id"]
    assert data["name"] == payload["name"]
    assert data["category_id"] == payload["category_id"]
    assert data["price"] == payload["price"]
    assert data["stock"] == payload["stock"]


def test_get_product_not_found(api, base_url):
    response = api.get(f"{base_url}/api/products/112233")

    assert response.status_code == 404


def test_get_product_invalid_id(api, base_url):
    response = api.get(f"{base_url}/api/products/abc")

    assert response.status_code == 400


def test_create_product_invalid_data(api, base_url):
    payload = {
        "category_id": "Invalid",
        "name": "",
        "description": "Invalid product",
        "price": -100,
        "stock": -5
    }

    response = api.post(
        f"{base_url}/api/products",
        json=payload
    )

    assert response.status_code == 400


def test_update_product_not_found(api, base_url, test_category):
    payload = {
        "category_id": test_category["id"],
        "name": "Updated product",
        "description": "Updated description",
        "price": 200,
        "stock": 10
    }

    response = api.put(
        f"{base_url}/api/products/11223",
        json=payload
    )

    assert response.status_code == 404


def test_update_product_invalid_data(api, base_url, test_product):
    payload = {
        "category_id": test_product["category_id"],
        "name": "", 
        "description": "Invalid update",
        "price": -100,
        "stock": -5
    }

    response = api.put(
        f"{base_url}/api/products/{test_product['id']}",
        json=payload
    )

    assert response.status_code == 400

def test_delete_product_not_found(api, base_url):
    response = api.delete(
        f"{base_url}/api/products/9999999"
    )

    assert response.status_code == 404


def test_delete_product_invalid_id(api, base_url):
    response = api.delete(
        f"{base_url}/api/products/abc"
    )

    assert response.status_code == 400