import uuid 

def test_register_success(api, base_url):
    unique_email = f"test_{uuid.uuid4().hex[:8]}@example.com"

    response = api.post(
        f"{base_url}/api/auth/register",
        json={
            "email": unique_email,
            "password": "TestPassword123!",
            "first_name": "Test",
            "last_name": "User"
        }
    )

    assert response.status_code == 201

    data = response.json()
    assert data is not None


def test_login_success(api, base_url, registered_user):
    response = api.post(
        f"{base_url}/api/auth/login",
        json=registered_user
    )

    assert response.status_code == 200

    data = response.json()

    assert "access_token" in data
    assert len(data["access_token"]) > 0


def test_login_wrong_password(api, base_url, registered_user):
    response = api.post(
        f"{base_url}/api/auth/login",
        json={
            "email": registered_user["email"],
            "password": "WrongPassword123!"
        }
    )

    assert response.status_code == 401