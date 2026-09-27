import React, { useEffect, useState } from "react";
import { createRoot } from "react-dom/client";
import { App } from "./App.jsx";
import { Launcher } from "./Launcher.jsx";
import { ClientApp } from "./ClientApp.jsx";
import "./styles.css";
import "./launcher.css";
import "./client.css";

const serverRoute = "#/iec104/server";
const clientRoute = "#/iec104/client";

function Prototype() {
  const [route, setRoute] = useState(() => window.location.hash);

  useEffect(() => {
    const onHashChange = () => setRoute(window.location.hash);
    window.addEventListener("hashchange", onHashChange);
    return () => window.removeEventListener("hashchange", onHashChange);
  }, []);

  if (route === serverRoute) return <App onBack={() => { window.location.hash = "#/"; }} />;
  if (route === clientRoute) return <ClientApp onBack={() => { window.location.hash = "#/"; }} />;
  return <Launcher onEnterServer={() => { window.location.hash = serverRoute; }} onEnterClient={() => { window.location.hash = clientRoute; }} />;
}

createRoot(document.getElementById("root")).render(
  <React.StrictMode>
    <Prototype />
  </React.StrictMode>,
);
