const saveBtn = document.querySelector("#saveBtn");
const exitSaveBtn = document.querySelector("#exitSaveBtn");
const exitBtn = document.querySelector("#exitBtn");
const container = document.getElementById("networks");
let activeInput = null;
let activeIndex = null;

function updateSaveButtonsState(activeInput) {
    console.log(activeInput.value)
    if (!saveBtn) return;

    if (!activeInput || activeInput.style.display === "none") {
        saveBtn.disabled = true;
        exitSaveBtn.disabled = true;
        return;
    }

    saveBtn.disabled = activeInput.value.length < 8;
    exitSaveBtn.disabled = activeInput.value.length < 8;
}

saveBtn.addEventListener("click", () => {
    let network_div = document.getElementById(activeIndex.toString());
    let ssid_element = network_div.querySelector(".trigger");
    console.log(`SSID: ${ssid_element.textContent} Password ${activeInput.value}`);
    sendCredentials(ssid_element.textContent, activeInput.value, 0);

    
})

exitSaveBtn.addEventListener("click", () => {
    let network_div = document.getElementById(activeIndex.toString());
    let ssid_element = network_div.querySelector(".trigger");
    console.log(`SSID: ${ssid_element.textContent} Password ${activeInput.value}`);
    sendCredentials(ssid_element.textContent, activeInput.value, 1);

    
})

exitBtn.addEventListener("click", () => {
    console.log("Shutting down...");
    sendCredentials("", "", 1);
})

async function sendCredentials(ssid, pass, restart){
    try {
        const response = await fetch('/setup', {
                                method: 'POST',
                                headers: { 'Content-Type': 'application/json' },
                                body: JSON.stringify([ssid, pass, restart])
                            });
    } catch (err) {
        console.error('Failed to fetch networks:', err);
    }
}

async function loadNetworks() {
    try {
        const response = await fetch('/get-networks');
        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);
        const data = await response.json();
        
        if (!container) return;
        container.innerHTML = "";

        
        if (saveBtn) saveBtn.disabled = true;

        if (data.length === 0) {
            const emptyMsg = document.createElement("p");
            emptyMsg.textContent = "No networks found";
            container.appendChild(emptyMsg);
            return;
        }

        data.forEach((e, i)=> {
            const networkDiv = document.createElement('div');
            networkDiv.className = "network";
            networkDiv.id = i;

            const ssidElement = document.createElement('button');
            ssidElement.className = "trigger";
            ssidElement.textContent = e[0] || "Unknown Network";

            // const rssiElement = document.createElement('p');
            // rssiElement.textContent = e[1] || "";


            const inputField = document.createElement("input");
            inputField.type = "password";
            inputField.style.display = "none";
            inputField.placeholder = "Enter password";

            inputField.addEventListener("input", () => {
                updateSaveButtonsState(activeInput);
            });

            networkDiv.addEventListener("click", () => {
                // Hide previous selection if it exists and is different
                if (activeInput && activeInput !== inputField) {
                    activeInput.style.display = "none";
                }

                inputField.style.display = "block";
                inputField.focus();

                activeInput = inputField;
                activeIndex = i;
                updateSaveButtonsState(activeInput);
            });

            networkDiv.appendChild(ssidElement);
            // networkDiv.appendChild(rssiElement);
            networkDiv.appendChild(inputField);
            container.appendChild(networkDiv);
        });
    } catch (err) {
        console.error('Failed to fetch networks:', err);
    }
}

window.onload = loadNetworks;
