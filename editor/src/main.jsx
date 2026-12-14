import { createRoot } from "react-dom/client";
import App from "./App.jsx";

const boot = document.getElementById("boot");
if (boot) boot.remove();
const root = document.getElementById("ardunodes-editor");
if (root) createRoot(root).render(<App />);
