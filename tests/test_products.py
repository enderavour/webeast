import pytest 

def test_get_products(api, base_url):
    response = api.get(f"{base_url}/api/products")

    assert response.status_code == 200

    data = response.json()
    assert isinstance(data, list)


def test_get_products_by_id(api, base_url, test_product):
    response = api.get(
        f"{base_url}/api/products/{test_product["id"]}"
    )

    assert response.status_code == 200

    data = response.json()

    assert data["id"] == test_product["id"]


