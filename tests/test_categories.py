import uuid 

def test_get_categories(api, base_url, test_category):
    response = api.get(f"{base_url}/api/categories")

    assert response.status_code == 200

    data = response.json()
    assert isinstance(data, list)

    assert any(
        category["id"] == test_category["id"]
        for category in data
    )



def test_category_by_id(api, base_url, test_category):
    response = api.get(
        f"{base_url}/api/categories/{test_category["id"]}"
    )

    assert response.status_code == 200

    data = response.json()

    assert data["id"] == test_category["id"]
    assert data["name"] == test_category["name"]
    assert data["description"] == test_category["description"]


def test_get_category_not_found(api, base_url):
    response = api.get(
        f"{base_url}/api/categories/999999"
    )

    assert response.status_code == 404


def test_create_category(api, base_url):
    payload = {
        "name": f"Test category {uuid.uuid4().hex[:8]}",
        "description": "Category created during testing"
    }

    response = api.post(
        f"{base_url}/api/categories",
        json=payload
    )

    assert response.status_code == 201


def test_create_category_invalid_data(api, base_url):
    payload = {
        "name": 123,
        "description": "Invalid category"
    }

    response = api.post(
        f"{base_url}/api/categories",
        json=payload
    )

    assert response.status_code == 400


def test_update_category(api, base_url, test_category, auth_headers):
    updated_name = f"Updated category {uuid.uuid4().hex[:8]}"

    payload = {
        "name": updated_name,
        "description": "Updated category description"
    }

    url = f"{base_url}/api/categories/{test_category["id"]}"

    response = api.put(url, json=payload, headers=auth_headers)

    print("STATUS:", response.status_code)
    print("HEADERS:", response.headers)
    print("BODY:", repr(response.content))

    print("PUT URL: ", url)
    print("PUT status: ", response.status_code)
    print("PUT response: ", response.text)

    assert response.status_code == 200

    get_response = api.get(
        f"{base_url}/api/categories/{test_category["id"]}"
    )

    print("GET status: ", get_response.status_code)
    print("GET response: ", get_response.text)

    assert get_response.status_code == 200

    data = get_response.json()

    assert data["name"] == updated_name
    assert data["description"] == payload["description"]



def test_update_category_not_found(api, base_url, auth_headers):
    payload = {
        "name": "Updated category",
        "description": "Updated description"
    }

    response = api.put(
        f"{base_url}/api/categories/999999",
        json=payload,
        headers=auth_headers
    )

    assert response.status_code == 404


def test_delete_category(api, base_url, auth_headers):
    payload = {
        "name": f"Delete category {uuid.uuid4().hex[:8]}",
        "description": "Category for deletion test"
    }

    created = api.post(
        f"{base_url}/api/categories",
        json=payload,
        headers=auth_headers
    )

    assert created.status_code == 201

    categories_response = api.get(
        f"{base_url}/api/categories"
    )

    assert categories_response.status_code == 200

    categories = categories_response.json()

    category = next(
        (
            item for item in categories
            if item["name"] == payload["name"]
        ),
        None
    )

    assert category is not None 

    deleted = api.delete(
        f"{base_url}/api/categories/{category["id"]}",
        headers=auth_headers
    )

    assert deleted.status_code in (200, 204)

    get_response = api.get(
        f"{base_url}/api/categories/{category["id"]}"
    )

    assert get_response.status_code == 404


def test_delete_category_not_found(api, base_url, auth_headers):
    response = api.delete(
        f"{base_url}/api/categories/999999",
        headers=auth_headers
    )

    print(response.json())

    assert response.status_code == 404

