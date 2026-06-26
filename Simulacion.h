// ============================================================
//  Simulacion.h — Dashboard de Simulacion en Vivo
//
//  Descripcion:
//    Pagina HTML embebida en PROGMEM para el panel de control
//    tactico del S.A.E.Ta. Muestra en tiempo real:
//      - Mapa con posicion GNSS (Leaflet)
//      - Estado del fusil FX-05 (modo, disparos, cargador)
//      - Telemetria inercial (pitch, roll, yaw)
//      - Telemetria GNSS (satelites, velocidad, coordenadas)
//      - Temporizador de sesion
//
//  Ruta: /simulacion
//  WebSocket: ws://<IP>:81/
// ============================================================

// Declaracion del array de caracteres que contiene todo el HTML embebido
// PROGMEM indica que se almacena en la memoria flash del ESP32 en lugar de RAM
// Esto ahorra valiosa memoria RAM (aprox 15KB en este caso)
// La macro R"rawliteral(...)rawliteral" permite escribir texto multilinea sin escapar caracteres especiales
const char simulacion_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<!-- Declaracion de documento HTML5 -->
<html lang="es">
<!-- Raiz del documento, idioma espanol -->
<head>
  <!-- Metadatos y configuracion de la pagina -->
  <meta charset="UTF-8">
  <!-- Codificacion UTF-8 para soportar caracteres especiales (tildes, enes) -->
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <!-- Viewport responsive: adapta la escala a dispositivos moviles -->
  <title>S.A.E.T.A. &middot; Simulacion en Vivo</title>
  <!-- Titulo que aparece en la pestana del navegador, &middot; es punto medio -->

  <!-- ============================================================
       LEAFLET (Biblioteca de mapas interactivos - version offline)
       ============================================================ -->
  <link rel="stylesheet" href="leaflet.css">
  <!-- Hoja de estilos CSS de Leaflet (servida desde LittleFS) -->
  <script src="leaflet.js"></script>
  <!-- Biblioteca JavaScript de Leaflet (servida desde LittleFS) -->
  <!-- Nota: Se usa Leaflet offline con tiles locales en /tiles/ para operacion sin internet -->

  <style>
    /* ============================================================
       VARIABLES CSS (Custom Properties / Tema del dashboard tactico)
       ============================================================ */
    :root {
      --bg:       #f4f6f9;
      /* Gris muy claro: fondo general de la pagina */
      --panel:    #ffffff;
      /* Blanco: fondo de las tarjetas y paneles */
      --border:   #e0e0e0;
      /* Gris claro: bordes de tarjetas y separadores */
      --text:     #333333;
      /* Gris oscuro: texto principal */
      --text-dim: #666666;
      /* Gris medio: texto secundario, etiquetas */
      --accent:   #6E1C32;
      /* Rojo vino/borgona: color de acento para elementos activos, modo de tiro */
      --navy:     #003B5C;
      /* Azul marino: color institucional, encabezados, bordes de tarjetas */
      --gold:     #d4a017;
      /* Dorado/amarillo oscuro: temporizador, elementos destacados */
      --green:    #248a3d;
      /* Verde: estados exitosos, conexiones activas, boton iniciar */
      --red:      #ff3b30;
      /* Rojo: errores, desconexiones, disparos, rastro GPS */
    }

    /* ============================================================
       ESTILOS BASE (Reset y configuracion general)
       ============================================================ */
    * { box-sizing: border-box; }
    /* box-sizing: border-box hace que el padding y el borde no aumenten el ancho total del elemento
       Esto facilita los calculos de layout y evita desbordamientos inesperados */

    html, body {
      height: 100%;
      /* Altura del 100% para ocupar toda la pantalla */
      margin: 0;
      /* Eliminar margen por defecto del navegador */
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      /* Fuente del sistema con fallback */
      background: var(--bg);
      /* Fondo gris muy claro */
      color: var(--text);
      /* Color del texto principal */
    }

    /* ============================================================
       LAYOUT PRINCIPAL (Contenedor de toda la aplicacion)
       ============================================================ */
    .app-container {
      max-width: 1400px;
      /* Ancho maximo para pantallas grandes (no se vea exagerado en 4K) */
      margin: 0 auto;
      /* Centrar horizontalmente */
      padding: 20px;
      /* Espacio interno de 20px en los lados */
      display: flex;
      /* Flexbox para organizar elementos verticalmente */
      flex-direction: column;
      /* Los elementos se apilan de arriba hacia abajo (columna) */
      height: 100vh;
      /* Altura del 100% del viewport (pantalla completa) */
    }

    /* ============================================================
       ENCABEZADO (Header con logo, titulo y estado de conexion)
       ============================================================ */
    .header {
      width: 100%;
      /* Ocupar todo el ancho */
      background: #fff;
      /* Fondo blanco */
      padding: 15px 20px;
      /* Espacio interno: 15px vertical, 20px horizontal */
      box-shadow: 0 2px 4px rgba(0,0,0,0.1);
      /* Sombra suave debajo del header */
      border-bottom: 4px solid var(--accent);
      /* Linea gruesa de color acento (vino) en la parte inferior */
      display: flex;
      /* Flexbox para alinear logo y estado */
      align-items: center;
      /* Centrar verticalmente los elementos */
      justify-content: space-between;
      /* Separar logo y estado a los extremos */
      border-radius: 8px;
      /* Esquinas redondeadas */
      margin-bottom: 15px;
      /* Espacio debajo del header */
      flex-shrink: 0;
      /* No encoger el header cuando el contenedor se reduce */
    }

    .header-brand {
      display: flex;
      /* Flexbox para alinear logo y texto horizontalmente */
      align-items: center;
      /* Centrar verticalmente logo y texto */
    }

    .header-logo {
      height: 65px;
      /* Altura fija del logo (escudo de la Sedena) */
      margin-right: 20px;
      /* Espacio entre logo y texto */
    }

    .header-text {
      color: var(--accent);
      /* Color vino para el texto institucional */
      font-weight: bold;
      /* Texto en negrita */
      font-size: 28px;
      /* Tamano grande para el titulo principal */
      line-height: 1.1;
      /* Interlineado reducido para que titulo y subtitulo esten juntos */
    }

    .header-subtitle {
      font-size: 15px;
      /* Tamano de fuente del subtitulo */
      color: var(--text-dim);
      /* Gris medio para el subtitulo */
      display: block;
      /* El subtitulo ocupa su propia linea */
      margin-top: 4px;
      /* Pequeno espacio entre titulo y subtitulo */
    }

    /* ============================================================
       INDICADOR DE CONEXION (Badge de estado WebSocket)
       ============================================================ */
    .status-badge {
      border: 1px solid #ccc;
      /* Borde gris claro */
      padding: 6px 12px;
      /* Espacio interno reducido */
      font-size: 11px;
      /* Texto pequeno para estado */
      font-weight: bold;
      /* Texto en negrita */
      color: #666;
      /* Gris medio para estado desconectado */
      border-radius: 4px;
      /* Esquinas redondeadas */
      display: flex;
      /* Flexbox para alinear punto y texto */
      align-items: center;
      /* Centrar verticalmente punto y texto */
      background: #fff;
      /* Fondo blanco */
    }

    .status-badge .dot {
      width: 8px;
      /* Ancho del punto de estado */
      height: 8px;
      /* Alto del punto de estado */
      border-radius: 50%;
      /* Forma circular */
      margin-right: 8px;
      /* Espacio entre punto y texto */
      transition: background 0.3s;
      /* Transicion suave al cambiar color */
    }

    /* Estado conectado: colores verdes */
    .status-badge.ok   { color: var(--green); border-color: var(--green); }
    .status-badge.ok .dot   { background: #4cd964; }
    /* Estado desconectado: colores rojos */
    .status-badge.bad  { color: var(--red);  border-color: var(--red); }
    .status-badge.bad .dot  { background: var(--red); }

    /* ============================================================
       BARRA DE SESION (Tirador activo + temporizador + botones)
       ============================================================ */
    .session-bar {
      background: var(--navy);
      /* Fondo azul marino para la barra de sesion */
      color: white;
      /* Texto blanco para contraste */
      padding: 12px 25px;
      /* Espacio interno generoso */
      border-radius: 8px;
      /* Esquinas redondeadas */
      margin-bottom: 20px;
      /* Espacio debajo de la barra */
      display: flex;
      /* Flexbox para separar info y temporizador */
      justify-content: space-between;
      /* Info a la izquierda, temporizador a la derecha */
      align-items: center;
      /* Centrar verticalmente */
      flex-shrink: 0;
      /* No encoger la barra */
    }

    .session-info {
      font-size: 16px;
      /* Tamano de fuente legible */
      font-weight: 600;
      /* Semi-bold para la info del tirador */
      letter-spacing: 1px;
      /* Espaciado para estilo institucional */
    }

    .session-info .highlight {
      color: var(--gold);
      /* Color dorado para resaltar nombre y matricula del tirador */
    }

    .timer-container {
      display: flex;
      /* Flexbox para alinear temporizador y botones */
      align-items: center;
      /* Centrar verticalmente */
      gap: 15px;
      /* Espacio de 15px entre temporizador y botones */
    }

    .timer-display {
      font-size: 28px;
      /* Tamano grande para el temporizador */
      font-weight: bold;
      /* Temporizador en negrita */
      font-family: 'Consolas', 'Courier New', monospace;
      /* Fuente monoespaciada para que los numeros no "salten" al cambiar */
      color: var(--gold);
      /* Color dorado para el temporizador */
    }

    /* ============================================================
       LAYOUT DE DOS COLUMNAS (Mapa + Panel derecho)
       ============================================================ */
    .main-layout {
      display: grid;
      /* Grid layout para organizar en dos columnas */
      grid-template-columns: 1.5fr 1fr;
      /* Columna izquierda (mapa): 1.5 partes, Columna derecha (panel): 1 parte */
      gap: 20px;
      /* Espacio de 20px entre las columnas */
      flex-grow: 1;
      /* Ocupar todo el espacio restante vertical */
      min-height: 0;
      /* Permitir que el grid se encoja si es necesario (evita overflow) */
    }

    /* ============================================================
       MAPA (Contenedor del mapa Leaflet)
       ============================================================ */
    .map-container {
      position: relative;
      /* Posicion relativa para que elementos internos se posicionen correctamente */
      border-radius: 8px;
      /* Esquinas redondeadas */
      overflow: hidden;
      /* Ocultar contenido que sobresalga de las esquinas redondeadas */
      border: 1px solid var(--border);
      /* Borde gris claro */
      box-shadow: 0 8px 25px rgba(0,0,0,0.05);
      /* Sombra muy suave */
      height: 100%;
      /* Ocupar toda la altura disponible del grid */
    }

    #map {
      height: 100%;
      /* Ocupar toda la altura del contenedor */
      width: 100%;
      /* Ocupar todo el ancho del contenedor */
      background: #e0e0e0;
      /* Fondo gris mientras carga el mapa (placeholder) */
    }

    /* ============================================================
       MARCADOR TIPO RADAR (Animacion de pulso en el mapa)
       ============================================================ */
    .radar-marker { position: relative; }
    /* Contenedor del marcador, posicion relativa para los elementos internos */

    .radar-dot {
      position: absolute;
      /* Posicion absoluta dentro del radar-marker */
      top: 4px;
      left: 4px;
      width: 14px;
      /* Tamano del punto central */
      height: 14px;
      background: var(--red);
      /* Color rojo para el punto central */
      border: 2px solid #fff;
      /* Borde blanco para resaltar */
      border-radius: 50%;
      /* Forma circular */
      box-shadow: 0 0 10px rgba(0,0,0,0.4);
      /* Sombra suave alrededor del punto */
      z-index: 2;
      /* Capa superior (encima del pulso) */
    }

    .radar-pulse {
      position: absolute;
      /* Posicion absoluta, centrada respecto al punto */
      top: 0;
      left: 0;
      width: 22px;
      /* Tamano inicial del pulso */
      height: 22px;
      background: rgba(255, 59, 48, 0.45);
      /* Rojo semitransparente (45% opacidad) */
      border-radius: 50%;
      /* Forma circular */
      animation: radar-ping 1.6s infinite ease-out;
      /* Animacion: nombre, duracion, infinita, funcion de easing */
      z-index: 1;
      /* Capa inferior (debajo del punto) */
    }

    /* Definicion de la animacion del radar */
    @keyframes radar-ping {
      0%   { transform: scale(0.5); opacity: 1; }
      /* Inicio: pequeno y opaco */
      100% { transform: scale(2.4); opacity: 0; }
      /* Fin: grande y transparente (efecto de onda expansiva) */
    }

    /* ============================================================
       PANEL DERECHO (Telemetria, estado del fusil, controles)
       ============================================================ */
    .right-panel {
      display: flex;
      /* Flexbox para apilar elementos verticalmente */
      flex-direction: column;
      /* Apilar de arriba hacia abajo */
      gap: 15px;
      /* Espacio de 15px entre elementos */
      overflow-y: auto;
      /* Scroll vertical si el contenido excede la altura */
      padding-right: 5px;
      /* Espacio para la barra de scroll */
    }

    .section-title {
      display: flex;
      /* Flexbox para alinear texto y linea divisoria */
      align-items: center;
      /* Centrar verticalmente */
      color: var(--navy);
      /* Color azul marino */
      font-weight: bold;
      /* Texto en negrita */
      font-size: 13px;
      /* Tamano pequeno para titulos de seccion */
      letter-spacing: 2px;
      /* Espaciado amplio para estilo tecnico */
      margin: 5px 0 10px;
      /* Margen: 5px arriba, 0 lados, 10px abajo */
      text-transform: uppercase;
      /* Mayusculas para estilo militar */
    }

    .section-title::after {
      /* Pseudo-elemento para crear la linea divisoria a la derecha del titulo */
      content: '';
      /* Contenido vacio (solo la linea) */
      flex: 1;
      /* Ocupar todo el espacio restante */
      border-bottom: 1px solid #ccc;
      /* Linea gris clara */
      margin-left: 15px;
      /* Espacio entre texto y linea */
    }

    /* ============================================================
       TARJETAS (Cards grandes: modo, disparos, cargador)
       ============================================================ */
    .card {
      position: relative;
      /* Posicion relativa para el pseudo-elemento ::before */
      background: var(--panel);
      /* Fondo blanco */
      padding: 20px 15px;
      /* Espacio interno: 20px vertical, 15px horizontal */
      border-radius: 8px;
      /* Esquinas redondeadas */
      border: 1px solid var(--border);
      /* Borde gris claro */
      text-align: center;
      /* Centrar texto */
      box-shadow: 0 4px 15px rgba(0,0,0,0.03);
      /* Sombra muy sutil */
    }

    .card::before {
      /* Pseudo-elemento para la barra de color superior */
      content: '';
      /* Contenido vacio */
      position: absolute;
      /* Posicion absoluta respecto a la tarjeta */
      left: 0;
      right: 0;
      top: 0;
      height: 4px;
      /* Barra de 4px de alto */
      background: var(--navy);
      /* Color azul marino por defecto */
      border-radius: 8px 8px 0 0;
      /* Redondear solo las esquinas superiores */
    }

    /* Variantes de color para la barra superior de las tarjetas */
    .card.accent::before { background: var(--accent); }
    /* Barra vino para tarjetas de acento (modo de tiro) */
    .card.gold::before   { background: var(--gold); }
    /* Barra dorada para tarjetas de estado (cargador) */

    .card .label {
      color: var(--text-dim);
      /* Gris medio para etiquetas */
      font-size: 12px;
      /* Texto pequeno */
      letter-spacing: 1px;
      /* Espaciado para estilo tecnico */
      margin-bottom: 8px;
      /* Espacio entre etiqueta y valor */
      font-weight: bold;
      /* Etiquetas en negrita */
      text-transform: uppercase;
      /* Mayusculas */
    }

    .card .value-large {
      color: var(--accent);
      /* Color vino para valores grandes */
      font-weight: 900;
      /* Extra bold (negrita fuerte) */
      font-size: 38px;
      /* Tamano muy grande para destacar */
      font-family: 'Consolas', 'Courier New', monospace;
      /* Fuente monoespaciada para datos numericos */
    }

    .card .value-medium {
      color: var(--navy);
      /* Color azul marino */
      font-weight: 700;
      /* Bold */
      font-size: 24px;
      /* Tamano mediano */
      font-family: 'Consolas', 'Courier New', monospace;
      /* Fuente monoespaciada */
    }

    /* ============================================================
       GRID DE DATOS PEQUENOS (Pitch, Roll, Yaw, Sats, Vel, Coords)
       ============================================================ */
    .grid-small {
      display: grid;
      /* Grid layout para organizar tarjetas pequenas */
      grid-template-columns: repeat(2, 1fr);
      /* 2 columnas de igual ancho */
      gap: 10px;
      /* Espacio de 10px entre tarjetas */
      margin-bottom: 15px;
      /* Espacio debajo del grid */
    }

    .card-small {
      background: #fff;
      /* Fondo blanco */
      border: 1px solid var(--border);
      /* Borde gris claro */
      padding: 10px;
      /* Espacio interno reducido */
      border-radius: 6px;
      /* Esquinas ligeramente redondeadas */
      text-align: center;
      /* Centrar texto */
    }

    .card-small .label {
      font-size: 10px;
      /* Texto muy pequeno para etiquetas compactas */
      margin-bottom: 4px;
      /* Pequeno espacio entre etiqueta y valor */
      font-weight: bold;
      /* Etiquetas en negrita */
      text-transform: uppercase;
      /* Mayusculas */
      color: var(--text-dim);
      /* Gris medio */
    }

    .card-small .value {
      font-size: 16px;
      /* Tamano de fuente para valores pequenos */
      font-weight: bold;
      /* Valores en negrita */
      color: var(--navy);
      /* Color azul marino */
      font-family: 'Consolas', 'Courier New', monospace;
      /* Fuente monoespaciada */
    }

    /* ============================================================
       BOTONES (Controles del dashboard)
       ============================================================ */
    .btn {
      padding: 12px;
      /* Espacio interno */
      border: none;
      /* Sin borde por defecto */
      border-radius: 4px;
      /* Esquinas redondeadas */
      font-weight: bold;
      /* Texto en negrita */
      cursor: pointer;
      /* Cursor de mano */
      color: #fff;
      /* Texto blanco por defecto */
      font-size: 12px;
      /* Tamano de fuente */
      transition: opacity 0.3s;
      /* Transicion suave al hover */
      width: 100%;
      /* Ocupar todo el ancho */
      text-transform: uppercase;
      /* Mayusculas */
    }

    .btn:hover { opacity: 0.9; }
    /* Reducir opacidad ligeramente al pasar el mouse */

    /* Variantes de color para los botones */
    .btn-navy    { background-color: var(--navy); }
    /* Azul marino: boton mostrar/ocultar GNSS */
    .btn-accent  { background-color: var(--accent); }
    /* Vino: acciones principales */
    .btn-green   { background-color: var(--green); }
    /* Verde: iniciar sesion */
    .btn-red     { background-color: var(--red); }
    /* Rojo: finalizar sesion */
    .btn-outline { background-color: #fff; color: var(--text-dim); border: 1px solid #ccc; }
    /* Outline: fondo blanco, texto gris, borde gris */

    /* ============================================================
       PANEL GNSS EXPANDIBLE (Detalles de telemetria GPS)
       ============================================================ */
    #panelGNSS {
      display: none;
      /* Oculto por defecto (se muestra/oculta via JavaScript) */
      margin-top: 15px;
      /* Espacio superior */
      padding: 15px;
      /* Espacio interno */
      background: #eef1f5;
      /* Fondo gris azulado claro */
      border-radius: 8px;
      /* Esquinas redondeadas */
      border: 1px solid #d5dbe3;
      /* Borde gris azulado */
    }

    /* ============================================================
       UTILIDADES (Clases auxiliares)
       ============================================================ */
    .nav-back {
      display: inline-block;
      /* Elemento en linea pero con propiedades de bloque */
      margin-bottom: 10px;
      /* Espacio debajo del enlace */
      color: var(--navy);
      /* Color azul marino */
      text-decoration: none;
      /* Sin subrayado por defecto */
      font-size: 14px;
      /* Tamano de fuente */
      font-weight: bold;
      /* Texto en negrita */
    }

    .nav-back:hover { text-decoration: underline; }
    /* Subrayar al pasar el mouse */

    .col-span-2 { grid-column: span 2; }
    /* Hacer que un elemento ocupe 2 columnas en el grid (usado para Yaw y Coordenadas) */
  </style>
</head>
<body>

<!-- ============================================================
     CONTENEDOR PRINCIPAL DE LA APLICACION
     ============================================================ -->
<div class="app-container">
  <!-- Enlace para volver a la pagina de acceso (Interfaz.h) -->
  <a href="/" class="nav-back">&larr; Volver al Acceso</a>

  <!-- ============================================================
       ENCABEZADO (Header con logo Sedena y estado de conexion)
       ============================================================ -->
  <header class="header">
    <div class="header-brand">
      <!-- Logo del escudo de la Sedena, servido desde LittleFS (/escudo.png) -->
      <img class="header-logo" src="/escudo.png" alt="Escudo Sedena">
      <div class="header-text">
        Defensa
        <span class="header-subtitle">Secretaria de la Defensa Nacional</span>
      </div>
    </div>
    <!-- Indicador de conexion WebSocket: clase 'bad' por defecto (desconectado) -->
    <div id="cajaEstado" class="status-badge bad">
      <div class="dot"></div>
      <span id="textoEstado">Buscando Fusil FX-05...</span>
    </div>
  </header>

  <!-- ============================================================
       BARRA DE SESION (Tirador activo + temporizador + botones)
       ============================================================ -->
  <div class="session-bar">
    <div class="session-info">
      <!-- Nombre del tirador: se carga desde sessionStorage (guardado en Interfaz.h) -->
      Tirador Activo:
      <span class="highlight" id="nombreTirador">Cargando...</span>
      &nbsp;|&nbsp; Matricula:
      <!-- Matricula del tirador: se carga desde sessionStorage -->
      <span class="highlight" id="matriculaTirador">...</span>
    </div>
    <div class="timer-container">
      <!-- Temporizador: muestra HH:MM:SS de la sesion activa -->
      <div class="timer-display" id="displayTemporizador">00:00:00</div>
      <!-- Boton iniciar sesion: verde, visible por defecto -->
      <button id="btnIniciar" class="btn btn-green" style="width:auto; padding:10px 20px;"
              onclick="iniciarSesion()">INICIAR SESION</button>
      <!-- Boton finalizar sesion: rojo, oculto por defecto -->
      <button id="btnFinalizar" class="btn btn-red" style="width:auto; padding:10px 20px; display:none;"
              onclick="finalizarSesion()">FINALIZAR SESION</button>
    </div>
  </div>

  <!-- ============================================================
       CONTENIDO PRINCIPAL: MAPA + PANEL DERECHO
       ============================================================ -->
  <div class="main-layout">
    <!-- ============================================================
         MAPA (Leaflet con tiles offline)
         ============================================================ -->
    <div class="map-container">
      <!-- Div donde Leaflet renderiza el mapa -->
      <div id="map"></div>
    </div>

    <!-- ============================================================
         PANEL DERECHO (Telemetria y estado del fusil)
         ============================================================ -->
    <div class="right-panel">
      <!-- Titulo de seccion: Estado del Fusil FX-05 -->
      <div class="section-title">Estado del Fusil FX-05</div>

      <!-- Tarjeta: Modo de Tiro (clase accent = barra vino) -->
      <div class="card accent">
        <div class="label">Modo de Tiro</div>
        <div class="value-large" id="valModo">--</div>
        <!-- ID valModo: se actualiza con datos del WebSocket (SEGURO, AUTOMATICO, REPETICION) -->
      </div>

      <!-- Tarjeta: Disparos Realizados (barra azul marino por defecto) -->
      <div class="card">
        <div class="label">Disparos Realizados</div>
        <div class="value-large" id="valDisparos">0</div>
        <!-- ID valDisparos: se actualiza con cada evento de disparo via WebSocket -->
      </div>

      <!-- Tarjeta: Estado del Cargador (clase gold = barra dorada) -->
      <div class="card gold">
        <div class="label">Estado del Cargador</div>
        <div class="value-large" id="valCargador">--</div>
        <!-- ID valCargador: VALIDO (OK) o RETIRADO -->
      </div>

      <!-- Titulo de seccion: Datos Inerciales (IMU) -->
      <div class="section-title" style="margin-top:10px;">Datos Inerciales (IMU)</div>
      <!-- Grid de 2 columnas para Pitch, Roll y Yaw -->
      <div class="grid-small">
        <div class="card-small">
          <div class="label">Pitch</div>
          <div class="value medium" id="valPitch">--</div>
          <!-- ID valPitch: inclinacion hacia arriba/abajo (cabeceo) en grados -->
        </div>
        <div class="card-small">
          <div class="label">Roll</div>
          <div class="value medium" id="valRoll">--</div>
          <!-- ID valRoll: inclinacion lateral (alabeo) en grados -->
        </div>
        <!-- col-span-2: Yaw ocupa las 2 columnas (mas ancho) -->
        <div class="card-small col-span-2">
          <div class="label">Yaw</div>
          <div class="value medium" id="valYaw">--</div>
          <!-- ID valYaw: orientacion en el plano horizontal (guiinada) en grados -->
        </div>
      </div>

      <!-- Boton para mostrar/ocultar el panel de detalles GNSS -->
      <button id="btnToggleGNSS" class="btn btn-navy" onclick="togglePanelGNSS()">
        + Mostrar Telemetria GNSS
      </button>

      <!-- ============================================================
           PANEL DE DETALLES GNSS (Expandible, oculto por defecto)
           ============================================================ -->
      <div id="panelGNSS">
        <div class="grid-small">
          <div class="card-small">
            <div class="label">Sats</div>
            <div class="value" id="valSats">--</div>
            <!-- ID valSats: numero de satelites visibles -->
          </div>
          <div class="card-small">
            <div class="label">Vel (km/h)</div>
            <div class="value" id="valVel">--</div>
            <!-- ID valVel: velocidad en km/h -->
          </div>
          <!-- col-span-2: Coordenadas ocupan las 2 columnas (mas ancho para lat, lon) -->
          <div class="card-small col-span-2">
            <div class="label">Coordenadas</div>
            <div class="value" style="font-size:13px;" id="valCoords">-- , --</div>
            <!-- ID valCoords: latitud y longitud con 5 decimales -->
          </div>
        </div>
      </div>
    </div>
  </div>
</div>

<!-- ============================================================
     JAVASCRIPT: Logica del dashboard tactico
     ============================================================ -->
<script>
  // ============================================================
  //  CONFIGURACION Y ESTADO (Variables globales)
  // ============================================================

  // Construir la URL del WebSocket usando el hostname actual y puerto 81
  // window.location.hostname obtiene la IP o dominio del ESP32
  // Ejemplo: ws://192.168.1.100:81/
  const WS_URL = 'ws://' + window.location.hostname + ':81/';

  let mapa = null;
  // Instancia del mapa Leaflet (inicializada en inicializarMapa)
  let marcadorActual = null;
  // Marcador del radar en el mapa (se actualiza con cada nueva posicion GPS)
  let iconoRadar = null;
  // Icono personalizado con animacion de pulso para el marcador
  let ws = null;
  // Instancia del WebSocket (inicializada en conectarWebSocket)

  // Estado de la sesion de entrenamiento
  let sesionActiva   = false;
  // Flag: true cuando la sesion esta en curso (temporizador corriendo)
  let segundosSesion = 0;
  // Contador de segundos transcurridos desde el inicio de la sesion
  let intervaloTemporizador = null;
  // Referencia al setInterval del temporizador (para poder detenerlo con clearInterval)

  // Array para guardar el rastro GPS (track log / historial de posiciones)
  let rastroGPS = [];
  // Cada nueva posicion valida se agrega a este array para dibujar la polilinea

  // ============================================================
  //  INICIALIZACION (Se ejecuta al cargar la pagina)
  // ============================================================

  /**
   * Inicializa la aplicacion completa:
   * 1. Carga datos del tirador desde sessionStorage (guardados en Interfaz.h)
   * 2. Inicializa el mapa Leaflet con tiles offline
   * 3. Conecta el WebSocket al ESP32
   */
  function inicializarApp() {
    // Cargar datos del tirador desde sessionStorage (persisten durante la sesion del navegador)
    const nombre     = sessionStorage.getItem('tiradorNombre');
    const matricula  = sessionStorage.getItem('tiradorMatricula');

    // Actualizar la barra de sesion con los datos del tirador si existen
    if (nombre)    document.getElementById('nombreTirador').textContent    = nombre;
    if (matricula) document.getElementById('matriculaTirador').textContent = matricula;

    // Inicializar el mapa Leaflet (con tiles offline desde LittleFS)
    inicializarMapa();

    // Conectar WebSocket para recibir telemetria en tiempo real
    conectarWebSocket();
  }

  /**
   * Inicializa el mapa Leaflet con tiles offline.
   * Usa tiles locales almacenados en LittleFS (/tiles/{z}/{x}/{y}.jpg).
   * Si Leaflet no esta disponible, muestra un warning en consola.
   */
  function inicializarMapa() {
    try {
      // Verificar que Leaflet cargo correctamente (leaflet.js debe estar en LittleFS)
      if (typeof L === 'undefined') {
        throw new Error('Leaflet no cargo (revise /leaflet.js en LittleFS)');
      }

      // Crear icono personalizado para el marcador en el mapa
      // Usa un div con animacion CSS de pulso (radar-ping)
      iconoRadar = L.divIcon({
        className: '',
        // Sin clase CSS adicional (el estilo esta en el HTML del icono)
        html: `
          <div class="radar-marker">
            <div class="radar-pulse"></div>
            <div class="radar-dot"></div>
          </div>`,
        // HTML del icono: punto rojo con onda expansiva animada
        iconSize:     [22, 22],
        // Tamano del icono: 22x22 pixeles
        iconAnchor:   [11, 11]
        // Punto de anclaje: centro del icono (11, 11) para que se centre en la coordenada
      });

      // Coordenadas por defecto: Heroico Colegio Militar (CDMX)
      // 19.4144, -99.1915 son las coordenadas aproximadas del campus
      mapa = L.map('map', { zoomControl: false }).setView([19.4144, -99.1915], 16);
      // zoomControl: false oculta los botones de zoom +/- (mas limpio)
      // setView: centra el mapa en las coordenadas con zoom 16 (nivel de calle)

      // Cargar capa de tiles offline desde LittleFS
      L.tileLayer('/tiles/{z}/{x}/{y}.jpg', {
        // {z} = nivel de zoom, {x} = columna, {y} = fila (formato estandar de tiles)
        tms: true,
        // Tile Map Service: sistema de coordenadas de tiles (invierte Y)
        minZoom: 16,
        // Zoom minimo: 16 (nivel de calle, no permite alejar mucho)
        maxZoom: 18,
        // Zoom maximo: 18 (muy cercano, detalle de edificios)
        maxNativeZoom: 16
        // Zoom maximo nativo de los tiles: 16 (si hace zoom mas, interpola)
      }).addTo(mapa);

      console.log('[Mapa] Inicializado correctamente');
    } catch (error) {
      // Si falla la carga (faltan archivos de tiles o leaflet.js)
      console.warn('[Mapa] No disponible. Faltan archivos de tiles en memoria:', error.message);
    }
  }

  // ============================================================
  //  WEBSOCKET (Conexion en tiempo real con el ESP32)
  // ============================================================

  /**
   * Inicializa la conexion WebSocket con reintento automatico.
   * Intenta conectar al ESP32 en el puerto 81 y si falla, reintenta cada 2 segundos.
   */
  function conectarWebSocket() {
    // Crear nueva instancia de WebSocket apuntando al ESP32
    ws = new WebSocket(WS_URL);

    // Evento: Conexion establecida exitosamente
    ws.onopen = () => {
      actualizarEstadoConexion(true);
      console.log('[WS] Conectado al servidor');
    };

    // Evento: Conexion cerrada (por error, timeout o reinicio del ESP32)
    ws.onclose = () => {
      actualizarEstadoConexion(false);
      console.warn('[WS] Desconectado. Reintentando en 2s...');
      // Reintentar conexion despues de 2 segundos (reconexion automatica)
      setTimeout(conectarWebSocket, 2000);
    };

    // Evento: Error en la conexion WebSocket
    ws.onerror = (error) => {
      console.error('[WS] Error:', error);
    };

    // Evento: Mensaje recibido del ESP32
    ws.onmessage = (evento) => {
      procesarMensajeWebSocket(evento.data);
    };
  }

  /**
   * Actualiza el indicador visual de conexion en el header.
   * Cambia colores y texto segun el estado de la conexion.
   * @param {boolean} estaConectado - true si el WebSocket esta conectado, false si no.
   */
  function actualizarEstadoConexion(estaConectado) {
    const cajaEstado  = document.getElementById('cajaEstado');
    const textoEstado = document.getElementById('textoEstado');

    if (estaConectado) {
      // Cambiar a clase 'ok' (colores verdes)
      cajaEstado.className  = 'status-badge ok';
      textoEstado.textContent = 'CONECTADO';
    } else {
      // Cambiar a clase 'bad' (colores rojos)
      cajaEstado.className  = 'status-badge bad';
      textoEstado.textContent = 'DESCONECTADO';
    }
  }

  // ============================================================
  //  PROCESAMIENTO DE MENSAJES (Parser de telemetria del ESP32)
  // ============================================================

  /**
   * Procesa un mensaje recibido del ESP32 via WebSocket.
   * Determina el tipo de mensaje y lo redirige al parser correspondiente.
   * Formatos soportados:
   *   - JSON: eventos del blaster (modo, disparos, cargador)
   *   - GNSS:sats|fix|valid|lat|lon|hdop|vel: telemetria GPS
   *   - IMU:pitch|roll|yaw: telemetria inercial
   * @param {string} mensaje - Mensaje crudo recibido del WebSocket.
   */
  function procesarMensajeWebSocket(mensaje) {
    // --- Mensajes JSON (eventos del blaster/disparo) ---
    if (mensaje.startsWith('{')) {
      try {
        const datos = JSON.parse(mensaje);
        // Parsear el JSON recibido
        procesarEventoJSON(datos);
        // Procesar el objeto JSON (evento del blaster)
      } catch (error) {
        console.error('[WS] Error parseando JSON:', error);
      }
      return;
    }

    // --- Mensajes GNSS (telemetria de posicion) ---
    if (mensaje.startsWith('GNSS:')) {
      // Extraer el payload despues del prefijo "GNSS:"
      procesarTelemetriaGNSS(mensaje.substring(5));
      return;
    }

    // --- Mensajes IMU (telemetria inercial) ---
    if (mensaje.startsWith('IMU:')) {
      // Extraer el payload despues del prefijo "IMU:"
      procesarTelemetriaIMU(mensaje.substring(4));
      return;
    }
  }

  /**
   * Procesa eventos JSON del blaster (modo de tiro, disparos, cargador).
   * Actualiza las tarjetas correspondientes en el panel derecho.
   * @param {Object} datos - Objeto JSON parseado del mensaje WebSocket.
   */
  function procesarEventoJSON(datos) {
    // Verificar si es un evento de blaster o disparo
    if (datos.evt === 'blaster' || datos.evt === 'disparo') {
      // Modo de tiro: actualizar la tarjeta de modo
      if (datos.modo) {
        document.getElementById('valModo').textContent = datos.modo;
      }
      // Contador de disparos: usar 'n' (evento disparo) o 'disparos' (evento blaster)
      const disparos = datos.n ?? datos.disparos ?? 0;
      // ?? es el operador de coalescencia nula (nullish coalescing): usa el primer valor no nulo
      document.getElementById('valDisparos').textContent = disparos;

      // Estado del cargador: convertir booleano a texto legible
      const textoCargador = datos.cargador ? 'VALIDO (OK)' : 'RETIRADO';
      document.getElementById('valCargador').textContent = textoCargador;
    }
  }

  /**
   * Procesa telemetria GNSS del ESP32.
   * Formato esperado: sats|fix|valid|lat|lon|hdop|vel
   * Actualiza el panel GNSS, el mapa y el rastro GPS.
   * @param {string} payload - Cadena con datos GNSS separados por pipes (|).
   */
  function procesarTelemetriaGNSS(payload) {
    // Dividir el payload por el caracter pipe (|)
    const campos = payload.split('|');
    // Verificar que tenga al menos 7 campos (formato completo)
    if (campos.length < 7) return;

    // Actualizar la UI del panel GNSS
    document.getElementById('valSats').textContent    = campos[0];
    // campos[0] = numero de satelites visibles
    document.getElementById('valVel').textContent     = parseFloat(campos[6]).toFixed(1);
    // campos[6] = velocidad en km/h (formatear a 1 decimal)
    document.getElementById('valCoords').textContent  =
      parseFloat(campos[3]).toFixed(5) + ' , ' + parseFloat(campos[4]).toFixed(5);
    // campos[3] = latitud, campos[4] = longitud (formatear a 5 decimales = ~1m precision)

    // Actualizar el mapa si hay fix valido (campos[2] === '1')
    const tieneFix = (campos[2] === '1');
    if (tieneFix && mapa) {
      const lat = parseFloat(campos[3]);
      const lon = parseFloat(campos[4]);

      // Agregar punto al rastro GPS (historial de posiciones)
      const punto = [lat, lon];
      rastroGPS.push(punto);

      // Dibujar circulo rojo en la nueva posicion (punto del rastro)
      L.circleMarker(punto, {
        radius: 4,
        // Radio de 4 pixeles
        fillColor: '#ff3b30',
        // Relleno rojo
        color: '#ff3b30',
        // Borde rojo
        weight: 1,
        // Grosor del borde: 1px
        opacity: 0.8,
        // Opacidad del borde: 80%
        fillOpacity: 0.6
        // Opacidad del relleno: 60%
      }).addTo(mapa);

      // Opcional: dibujar linea conectando los puntos del rastro (polilinea punteada)
      if (rastroGPS.length > 1) {
        L.polyline(rastroGPS, {
          color: '#ff3b30',
          // Color rojo
          weight: 2,
          // Grosor de 2px
          opacity: 0.5,
          // Opacidad del 50%
          dashArray: '5, 5'
          // Linea punteada: 5px trazo, 5px espacio
        }).addTo(mapa);
      }

      // Actualizar o crear el marcador principal (radar con pulso)
      if (!marcadorActual) {
        // Primera vez: crear el marcador
        marcadorActual = L.marker([lat, lon], { icon: iconoRadar }).addTo(mapa);
      } else {
        // Actualizar posicion del marcador existente
        marcadorActual.setLatLng([lat, lon]);
      }
      // Centrar el mapa en la nueva posicion
      mapa.setView([lat, lon]);
    }
  }

  /**
   * Procesa telemetria IMU (Inertial Measurement Unit) del ESP32.
   * Formato esperado: pitch|roll|yaw
   * Actualiza las tarjetas de Pitch, Roll y Yaw en el panel derecho.
   * @param {string} payload - Cadena con datos IMU separados por pipes (|).
   */
  function procesarTelemetriaIMU(payload) {
    // Dividir el payload por el caracter pipe (|)
    const campos = payload.split('|');
    // Verificar que tenga al menos 3 campos
    if (campos.length < 3) return;

    // Actualizar las tarjetas de IMU con los valores recibidos + simbolo de grados
    document.getElementById('valPitch').textContent = campos[0] + '\u00B0';
    // \u00B0 es el simbolo de grados (°)
    document.getElementById('valRoll').textContent  = campos[1] + '\u00B0';
    document.getElementById('valYaw').textContent   = campos[2] + '\u00B0';
  }

  // ============================================================
  //  TEMPORIZADOR DE SESION (Control de tiempo de entrenamiento)
  // ============================================================

  /**
   * Inicia la sesion de entrenamiento.
   * Activa el temporizador, oculta el boton de iniciar y muestra el de finalizar.
   * No hace nada si la sesion ya esta activa.
   */
  function iniciarSesion() {
    if (sesionActiva) return;
    // Evitar iniciar si ya hay una sesion en curso

    sesionActiva   = true;
    // Marcar sesion como activa
    segundosSesion = 0;
    // Reiniciar contador de segundos

    // Ocultar boton de iniciar, mostrar boton de finalizar
    document.getElementById('btnIniciar').style.display   = 'none';
    document.getElementById('btnFinalizar').style.display = 'block';

    // Iniciar el temporizador: ejecutar actualizarTemporizador cada 1000ms (1 segundo)
    intervaloTemporizador = setInterval(actualizarTemporizador, 1000);
    console.log('[Sesion] Sesion iniciada');
  }

  /**
   * Finaliza la sesion de entrenamiento.
   * Detiene el temporizador, muestra alerta con total de disparos y reinicia la UI.
   * No hace nada si no hay sesion activa.
   */
  function finalizarSesion() {
    if (!sesionActiva) return;
    // Evitar finalizar si no hay sesion activa

    sesionActiva = false;
    // Marcar sesion como inactiva
    clearInterval(intervaloTemporizador);
    // Detener el setInterval del temporizador

    // Obtener el total de disparos realizados durante la sesion
    const totalDisparos = document.getElementById('valDisparos').textContent;

    // Mostrar boton de iniciar (ahora como "Nueva Sesion"), ocultar finalizar
    document.getElementById('btnIniciar').style.display     = 'block';
    document.getElementById('btnIniciar').textContent       = 'NUEVA SESION';
    document.getElementById('btnFinalizar').style.display   = 'none';

    // Mostrar alerta con resumen de la sesion
    alert('Sesion Finalizada. Total disparos: ' + totalDisparos);
    console.log('[Sesion] Sesion finalizada. Disparos:', totalDisparos);
  }

  /**
   * Actualiza el display del temporizador cada segundo.
   * Convierte segundos totales a formato HH:MM:SS.
   * Se ejecuta automaticamente via setInterval cada 1000ms.
   */
  function actualizarTemporizador() {
    segundosSesion++;
    // Incrementar contador de segundos

    // Calcular horas, minutos y segundos
    const horas   = String(Math.floor(segundosSesion / 3600)).padStart(2, '0');
    // Math.floor(segundos / 3600) = horas completas
    // padStart(2, '0') = rellenar con cero a la izquierda si es de 1 digito (ej: "5" -> "05")
    const minutos = String(Math.floor((segundosSesion % 3600) / 60)).padStart(2, '0');
    // (segundos % 3600) = segundos restantes despues de horas completas
    // / 60 = minutos completos de esos segundos restantes
    const segundos = String(segundosSesion % 60).padStart(2, '0');
    // segundos % 60 = segundos restantes despues de minutos completos

    // Actualizar el display del temporizador en formato HH:MM:SS
    document.getElementById('displayTemporizador').textContent = `${horas}:${minutos}:${segundos}`;
  }

  // ============================================================
  //  UI - CONTROLES (Mostrar/ocultar panel GNSS)
  // ============================================================

  /**
   * Muestra u oculta el panel de detalles GNSS.
   * Cambia el texto del boton segun el estado actual.
   */
  function togglePanelGNSS() {
    const panel = document.getElementById('panelGNSS');
    const boton = document.getElementById('btnToggleGNSS');
    // Verificar si el panel esta actualmente visible
    const estaVisible = (panel.style.display === 'block');

    if (estaVisible) {
      // Si esta visible, ocultarlo
      panel.style.display = 'none';
      boton.textContent = '+ Mostrar Telemetria GNSS';
    } else {
      // Si esta oculto, mostrarlo
      panel.style.display = 'block';
      boton.textContent = '- Ocultar Telemetria GNSS';
    }
  }

  // ============================================================
  //  ARRANQUE (Evento de carga de la pagina)
  // ============================================================

  // Agregar listener para ejecutar inicializarApp cuando el DOM este listo
  // 'load' se dispara cuando toda la pagina (HTML, CSS, imagenes, scripts) ha cargado completamente
  window.addEventListener('load', inicializarApp);
</script>

</body>
</html>
)rawliteral";
