const post_button = document.querySelector("#post");

post_button.addEventListener("click", async (event) => {
	try {
		const response = await fetch(
			"/post",
			{
				method: "POST",
				headers: {
					"Content-Type": "application/json"
				},
				body: JSON.stringify({
					number: 3560816851,
					string: "test data",
				})
		    }
		);

		const result = await response.text();

		if (!response.ok) {
			throw new Error(result || `HTTP Error ${response.status}`);
		}

		console.log(result);
	} catch (err) {
		console.error(err);
	}
});
