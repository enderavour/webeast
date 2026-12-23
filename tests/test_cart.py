
def test_get_cart_not_found(api, base_url, auth_headers):
    response = api.get(
        f"{base_url}/api/cart",
        headers=auth_headers
    )

    assert response.status_code == 404


def test_get_cart_with_items(api, base_url, auth_headers, test_product):
    add_response = api.post(
        f"{base_url}/api/cart/items",
        json={
            "product_id": test_product["id"],
            "quantity": 2
        },
        headers=auth_headers
    )

    assert add_response.status_code == 201

    response = api.get(
        f"{base_url}/api/cart",
        headers=auth_headers
    )

    assert response.status_code == 200

    data = response.json()

    assert "id" in data
    assert "items" in data
    assert isinstance(data["items"], list)
    assert len(data["items"]) == 1

    item = data["items"][0]

    assert item["product_id"] == test_product["id"]
    assert item["quantity"] == 2

    clear_response = api.delete(
        f"{base_url}/api/cart",
        headers=auth_headers
    )

    assert clear_response.status_code in (200, 204), clear_response.text


def test_clear_cart(api, base_url, auth_headers, test_product):
    add_response = api.post(
        f"{base_url}/api/cart/items",
        json={
            "product_id": test_product["id"],
            "quantity": 3
        },
        headers=auth_headers
    )

    assert add_response.status_code == 201

    delete_response = api.delete(
        f"{base_url}/api/cart",
        headers=auth_headers
    )

    assert delete_response.status_code == 200

    response = api.get(
        f"{base_url}/api/cart",
        headers=auth_headers
    )

    assert response.status_code == 200

    data = response.json()

    assert "id" in data
    assert data["items"] == []