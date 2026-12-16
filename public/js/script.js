const form = document.getElementById("registerForm");
const message = document.getElementById("message");
const submitBtn = document.getElementById("submitBtn");

form.addEventListener("submit", async (event) => {
	event.preventDefault();

	const password = form.password.value;
	const confirmPassword =
		document.getElementById("confirmPassword").value;

	if (password !== confirmPassword) {
		message.textContent = "Passwords do not match!";
		message.style.color = "red";
		return;
	}

	const userData = {
		name: form.name.value,
		email: form.email.value,
		password: password
	};

	submitBtn.disabled = true;
	message.textContent = "Sending registration...";
	message.style.color = "#333";

	try {
		const response = await fetch(
			"http://localhost:8000/register",
			{
				method: "POST",
				headers: {
					"Content-Type": "application/json"
				},
				body: JSON.stringify(userData)
		    }
		);

		const result = await response.text();

		if (!response.ok) {
			throw new Error(result || `HTTP Error ${response.status}`);
		}

		message.textContent = "Registration successful!";
		message.style.color = "green";
		form.reset();

	} catch (error) {
		message.textContent = "Registration failed: " + error.message;
		message.style.color = "red";
		console.error(error);
	} finally {
		submitBtn.disabled = false;
	}
});
