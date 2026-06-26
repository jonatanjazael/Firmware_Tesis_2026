// ============================================================
//  Interfaz.h — Pagina de Acceso Principal (Login)
//
//  Descripcion:
//    Pagina HTML embebida en PROGMEM para el acceso institucional
//    al S.A.E.Ta. Permite la autenticacion del tirador por
//    matricula, registro de nuevos tiradores, acceso como
//    invitado, y enlace al panel de administracion.
//
//  Ruta: /
//  WebSocket: ws://<IP>:81/
// ============================================================

// Declaracion del array de caracteres que contiene todo el HTML embebido
// PROGMEM indica que se almacena en la memoria flash del ESP32 en lugar de RAM
// Esto ahorra valiosa memoria RAM (aprox 10KB en este caso)
// La macro R"rawliteral(...)rawliteral" permite escribir texto multilinea sin escapar caracteres especiales
const char index_html[] PROGMEM = R"rawliteral(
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
    <title>S.A.E.T.A. &middot; Acceso</title>
    <!-- Titulo que aparece en la pestana del navegador, &middot; es punto medio -->
    <style>
        /* ============================================================
           VARIABLES CSS (Custom Properties / Tema del simulador)
           ============================================================ */
        :root {
            /* Variables de color definidas una sola vez y reutilizables en todo el documento */
            --color-navy:   #003B5C;
            /* Azul marino oscuro: color institucional principal (Escuela Militar) */
            --color-accent: #6E1C32;
            /* Rojo vino/borgona: color de acento para botones, bordes y elementos activos */
            --color-bg:     #f4f6f9;
            /* Gris muy claro: fondo general de la pagina */
            --color-text:   #333333;
            /* Gris oscuro: color principal del texto para buena legibilidad */
            --color-error:  #ff3b30;
            /* Rojo brillante: color para errores, validaciones fallidas y estados de alerta */
            --color-success:#248a3d;
            /* Verde: color para estados exitosos, conexiones activas y confirmaciones */
        }

        /* ============================================================
           ESTILOS BASE (Reset y configuracion general)
           ============================================================ */
        * { box-sizing: border-box; }
        /* box-sizing: border-box hace que el padding y el borde no aumenten el ancho total del elemento
           Esto facilita los calculos de layout y evita desbordamientos inesperados */

        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            /* Fuente del sistema con fallback: Segoe UI (Windows), Tahoma (legacy), Geneva (Mac), Verdana (web), sans-serif (generico) */
            background-color: var(--color-bg);
            /* Aplicar el color de fondo definido en las variables CSS */
            margin: 0;
            /* Eliminar margen por defecto del navegador */
            padding: 0;
            /* Eliminar padding por defecto del navegador */
            display: flex;
            /* Flexbox para organizar los elementos verticalmente */
            flex-direction: column;
            /* Los elementos se apilan de arriba hacia abajo (columna) */
            align-items: center;
            /* Centrar horizontalmente los elementos del flex */
            min-height: 100vh;
            /* Altura minima del 100% del viewport (pantalla completa) */
            color: var(--color-text);
            /* Color del texto principal */
        }

        /* ============================================================
           ENCABEZADO INSTITUCIONAL (Header con logo y titulo)
           ============================================================ */
        .header {
            width: 100%;
            /* Ocupar todo el ancho de la pantalla */
            background: #fff;
            /* Fondo blanco para el encabezado */
            padding: 15px 0;
            /* Espacio vertical de 15px, sin espacio horizontal */
            box-shadow: 0 2px 4px rgba(0,0,0,0.1);
            /* Sombra suave debajo del header: 2px abajo, 4px difuminado, 10% opacidad */
            border-bottom: 4px solid var(--color-accent);
            /* Linea gruesa de color acento (vino) en la parte inferior */
            position: relative;
            /* Posicion relativa para que el badge de estado se posicione absolutamente dentro de este contenedor */
        }

        /* Layout de tabla para alinear logo y texto horizontalmente */
        .header-layout {
            display: table;
            /* Usar display table para simular una tabla (compatibilidad con navegadores antiguos) */
            margin: 0 auto;
            /* Centrar horizontalmente el contenedor */
        }

        .header-row { display: table-row; }
        /* Fila de la tabla: contiene las celdas */

        .header-cell {
            display: table-cell;
            /* Celda de la tabla: permite alineacion vertical */
            vertical-align: middle;
            /* Centrar verticalmente el contenido de la celda */
        }

        .header-logo {
            height: 65px;
            /* Altura fija del logo (escudo de la Sedena) */
            margin-right: 20px;
            /* Espacio de 20px entre el logo y el texto */
        }

        .header-text {
            text-align: left;
            /* Alinear texto a la izquierda */
            color: var(--color-accent);
            /* Color vino para el texto institucional */
            font-weight: bold;
            /* Texto en negrita */
            font-size: 28px;
            /* Tamano grande para el titulo principal */
            line-height: 1.1;
            /* Interlineado reducido para que el titulo y subtitulo esten juntos */
        }

        .header-subtitle {
            font-size: 15px;
            /* Tamano de fuente del subtitulo */
            color: #555;
            /* Gris medio para el subtitulo */
            font-weight: normal;
            /* Subtitulo sin negrita */
            display: block;
            /* El subtitulo ocupa su propia linea */
            margin-top: 4px;
            /* Pequeno espacio entre el titulo y el subtitulo */
        }

        /* ============================================================
           INDICADOR DE CONEXION WEBSOCKET (Badge de estado)
           ============================================================ */
        .status-badge {
            position: absolute;
            /* Posicion absoluta respecto al header (que tiene position: relative) */
            right: 20px;
            /* 20px desde el borde derecho */
            top: 50%;
            /* Centrar verticalmente: 50% desde arriba */
            transform: translateY(-50%);
            /* Ajuste fino: subir la mitad de su propia altura para centrar perfectamente */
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
            /* Flexbox para alinear el punto y el texto */
            align-items: center;
            /* Centrar verticalmente el punto y el texto */
            letter-spacing: 1px;
            /* Espaciado entre letras para estilo tecnico */
            background: #fff;
            /* Fondo blanco */
        }

        .status-dot {
            width: 8px;
            /* Ancho del punto de estado */
            height: 8px;
            /* Alto del punto de estado */
            background: #ff3b30;
            /* Rojo por defecto (desconectado) */
            border-radius: 50%;
            /* Forma circular */
            margin-right: 8px;
            /* Espacio entre el punto y el texto */
            transition: background 0.3s;
            /* Transicion suave de color al cambiar de estado */
        }

        /* Estilos cuando el WebSocket esta conectado (clase 'conectado' anadida via JS) */
        .status-badge.conectado {
            color: var(--color-success);
            /* Texto verde cuando esta conectado */
            border-color: var(--color-success);
            /* Borde verde cuando esta conectado */
        }

        .status-badge.conectado .status-dot {
            background: #4cd964;
            /* Punto verde brillante cuando esta conectado */
        }

        /* ============================================================
           CONTENIDO PRINCIPAL (Tarjeta de login)
           ============================================================ */
        .container {
            margin-top: 40px;
            /* Espacio de 40px desde el header */
            text-align: center;
            /* Centrar texto horizontalmente */
            width: 100%;
            /* Ocupar todo el ancho disponible */
            max-width: 500px;
            /* Ancho maximo de 500px para que no se vea exagerado en pantallas grandes */
            padding: 0 20px;
            /* Espacio horizontal de 20px en los lados (para moviles) */
        }

        .main-title {
            color: var(--color-accent);
            /* Color vino para el titulo principal */
            font-size: 32px;
            /* Tamano grande para destacar */
            font-weight: 800;
            /* Extra bold (negrita fuerte) */
            letter-spacing: 6px;
            /* Espaciado amplio entre letras para estilo militar/institucional */
            margin-bottom: 8px;
            /* Espacio debajo del titulo */
        }

        .sub-title {
            color: #555;
            /* Gris medio */
            font-size: 13px;
            /* Texto pequeno */
            letter-spacing: 1px;
            /* Ligero espaciado */
            text-transform: uppercase;
            /* Mayusculas para estilo tecnico */
            margin-bottom: 30px;
            /* Espacio antes de la tarjeta */
            line-height: 1.5;
            /* Interlineado para mejor legibilidad */
        }

        .card {
            background: #fff;
            /* Fondo blanco para la tarjeta */
            border-radius: 8px;
            /* Esquinas redondeadas */
            padding: 35px;
            /* Espacio interno generoso */
            box-shadow: 0 8px 25px rgba(0,0,0,0.05);
            /* Sombra muy suave: 8px abajo, 25px difuminado, 5% opacidad */
            border-top: 4px solid var(--color-accent);
            /* Linea gruesa de color acento en la parte superior */
        }

        /* ============================================================
           FORMULARIOS (Campo de matricula y validaciones)
           ============================================================ */
        .form-group {
            text-align: left;
            /* Alinear etiquetas e inputs a la izquierda */
            margin-bottom: 20px;
            /* Espacio entre grupos de formulario */
        }

        .form-group label {
            display: block;
            /* Label como bloque (ocupa toda la linea) */
            font-size: 11px;
            /* Texto pequeno para etiquetas */
            color: #888;
            /* Gris claro para etiquetas secundarias */
            font-weight: 600;
            /* Semi-bold para etiquetas */
            margin-bottom: 8px;
            /* Espacio entre etiqueta y campo */
            letter-spacing: 1px;
            /* Espaciado para estilo tecnico */
            text-transform: uppercase;
            /* Mayusculas para estilo militar/institucional */
        }

        .form-group input {
            width: 100%;
            /* Ocupar todo el ancho de la tarjeta */
            padding: 12px;
            /* Espacio interno generoso para facil escritura */
            border: 1px solid #d0d0d0;
            /* Borde gris claro */
            border-radius: 4px;
            /* Esquinas ligeramente redondeadas */
            font-size: 14px;
            /* Tamano de fuente legible */
            outline: none;
            /* Eliminar el contorno azul por defecto del navegador */
            transition: border-color 0.3s;
            /* Transicion suave al cambiar el color del borde */
        }

        .form-group input:focus {
            border-color: var(--color-accent);
            /* Borde vino cuando el campo tiene foco (usuario escribiendo) */
        }

        /* Estilo de error aplicado via JavaScript cuando la matricula es invalida */
        .input-error {
            border-color: var(--color-error) !important;
            /* Borde rojo (important para sobrescribir el focus) */
            background-color: #fffafa;
            /* Fondo rosado muy claro para indicar error */
        }

        /* Mensaje de error que aparece debajo del campo de matricula */
        .error-text {
            background: var(--color-error);
            /* Fondo rojo */
            color: white;
            /* Texto blanco */
            padding: 10px;
            /* Espacio interno */
            font-size: 12px;
            /* Texto pequeno */
            font-weight: bold;
            /* Texto en negrita */
            border-radius: 4px;
            /* Esquinas redondeadas */
            margin-top: 8px;
            /* Espacio entre el input y el mensaje de error */
            display: none;
            /* Oculto por defecto (se muestra via JS cuando hay error) */
            text-align: center;
            /* Centrar texto del error */
        }

        /* ============================================================
           BOTONES (Acciones principales de la pagina)
           ============================================================ */
        .btn {
            width: 100%;
            /* Ocupar todo el ancho de la tarjeta */
            padding: 14px;
            /* Espacio interno generoso para facil clic */
            border: none;
            /* Sin borde por defecto */
            border-radius: 4px;
            /* Esquinas redondeadas */
            font-size: 13px;
            /* Tamano de fuente */
            font-weight: bold;
            /* Texto en negrita */
            cursor: pointer;
            /* Cursor de mano al pasar el mouse */
            margin-bottom: 12px;
            /* Espacio entre botones */
            transition: opacity 0.3s;
            /* Transicion suave al cambiar opacidad */
            letter-spacing: 1px;
            /* Espaciado para estilo institucional */
            text-transform: uppercase;
            /* Mayusculas para botones de accion */
        }

        .btn:hover { opacity: 0.9; }
        /* Reducir opacidad ligeramente al pasar el mouse (efecto visual sutil) */

        /* Boton primario: iniciar simulacion (color de acento vino) */
        .btn-primary {
            background-color: var(--color-accent);
            color: white;
        }

        /* Boton secundario: agregar tirador (color azul marino) */
        .btn-secondary {
            background-color: var(--color-navy);
            color: white;
        }

        /* Boton outline: invitado y panel admin (fondo transparente con borde) */
        .btn-outline {
            background-color: white;
            color: var(--color-navy);
            border: 2px solid var(--color-navy);
        }

        /* ============================================================
           SEPARADOR (Linea divisoria entre grupos de botones)
           ============================================================ */
        .divider {
            border: 0;
            /* Eliminar borde por defecto del hr */
            border-top: 1px solid #eee;
            /* Linea horizontal gris muy claro */
            margin: 25px 0;
            /* Espacio vertical de 25px arriba y abajo */
        }

        /* ============================================================
           MODAL DE REGISTRO (Ventana emergente para nuevo tirador)
           ============================================================ */
        .modal-overlay {
            position: fixed;
            /* Fijo en la pantalla, no se mueve con el scroll */
            top: 0;
            /* Desde la parte superior */
            left: 0;
            /* Desde la parte izquierda */
            width: 100%;
            /* Ocupar todo el ancho de la pantalla */
            height: 100%;
            /* Ocupar todo el alto de la pantalla */
            background: rgba(0,0,0,0.6);
            /* Fondo negro semitransparente (60% opacidad) para oscurecer la pagina */
            display: none;
            /* Oculto por defecto (se muestra via JS cuando se abre el modal) */
            justify-content: center;
            /* Centrar horizontalmente el contenido del modal */
            align-items: center;
            /* Centrar verticalmente el contenido del modal */
            z-index: 1000;
            /* Capa muy alta para que aparezca por encima de todo lo demas */
        }

        .modal-box {
            background: #fff;
            /* Fondo blanco para la caja del modal */
            padding: 35px;
            /* Espacio interno generoso */
            border-radius: 8px;
            /* Esquinas redondeadas */
            width: 90%;
            /* Ancho del 90% para dejar margen en pantallas pequenas */
            max-width: 400px;
            /* Ancho maximo de 400px para no verse exagerado */
            box-shadow: 0 10px 30px rgba(0,0,0,0.3);
            /* Sombra pronunciada: 10px abajo, 30px difuminado, 30% opacidad */
            border-top: 4px solid var(--color-navy);
            /* Linea azul marino en la parte superior (diferencia del modal del resto) */
            position: relative;
            /* Posicion relativa para que el boton de cerrar se posicione absolutamente */
        }

        .modal-close {
            position: absolute;
            /* Posicion absoluta dentro del modal-box */
            top: 15px;
            /* 15px desde arriba */
            right: 15px;
            /* 15px desde la derecha */
            cursor: pointer;
            /* Cursor de mano */
            font-size: 24px;
            /* Tamano grande para la X de cerrar */
            color: #888;
            /* Gris para la X */
            border: none;
            /* Sin borde */
            background: transparent;
            /* Sin fondo */
        }

        .modal-title {
            color: var(--color-navy);
            /* Color azul marino para el titulo del modal */
            font-size: 16px;
            /* Tamano de fuente del titulo */
            font-weight: bold;
            /* Titulo en negrita */
            margin-bottom: 25px;
            /* Espacio debajo del titulo */
            text-align: center;
            /* Centrar el titulo */
        }
    </style>
</head>
<body>

    <!-- ============================================================
         ENCABEZADO INSTITUCIONAL (Header con logo Sedena y estado)
         ============================================================ -->
    <header class="header">
        <!-- Layout de tabla para alinear logo y texto horizontalmente -->
        <div class="header-layout">
            <div class="header-row">
                <div class="header-cell">
                    <!-- Logo del escudo de la Sedena, servido desde LittleFS (/escudo.png) -->
                    <img class="header-logo" src="/escudo.png" alt="Escudo Sedena">
                </div>
                <div class="header-cell">
                    <div class="header-text">
                        Defensa
                        <!-- Subtitulo con nombre de la institucion -->
                        <span class="header-subtitle">Secretaria de la Defensa Nacional</span>
                    </div>
                </div>
            </div>
        </div>
        <!-- Indicador de conexion WebSocket: muestra si el ESP32 esta conectado -->
        <div id="indicadorConexion" class="status-badge">
            <!-- Punto de estado: rojo = desconectado, verde = conectado -->
            <div class="status-dot"></div>
            <!-- Texto del estado: cambia dinamicamente via JavaScript -->
            <span id="textoConexion">BUSCANDO FUSIL FX-05...</span>
        </div>
    </header>

    <!-- ============================================================
         CONTENIDO PRINCIPAL (Tarjeta de login y acciones)
         ============================================================ -->
    <main class="container">
        <!-- Titulo principal del sistema -->
        <div class="main-title">S.A.E.T.A.</div>
        <!-- Subtitulo descriptivo del sistema -->
        <div class="sub-title">
            Simulador Avanzado de Entrenamiento Tactico<br>
            FX-05 Xiuhcoatl
        </div>

        <!-- Tarjeta blanca que contiene el formulario y botones -->
        <div class="card">
            <!-- ============================================================
                 CAMPO DE MATRICULA (Autenticacion del tirador)
                 ============================================================ -->
            <div class="form-group">
                <label>Matricula del Tirador</label>
                <!-- Input de texto para ingresar la matricula -->
                <input type="text" id="campoMatricula" placeholder="Ej: D6205141"
                       oninput="limpiarError()" autocomplete="off" maxlength="16">
                <!-- oninput="limpiarError()": quita el estilo de error mientras el usuario escribe -->
                <!-- autocomplete="off": evita que el navegador sugiera autocompletados -->
                <!-- maxlength="16": maximo 16 caracteres (limite de matriculas militares) -->

                <!-- Mensaje de error oculto por defecto, se muestra cuando la matricula no es valida -->
                <div id="mensajeError" class="error-text">
                    <!-- &cross; es la entidad HTML para una X (cruz) -->
                    &cross; MATRICULA NO REGISTRADA EN EL SISTEMA
                </div>
            </div>

            <!-- ============================================================
                 BOTONES DE ACCION PRINCIPALES
                 ============================================================ -->
            <!-- Boton primario: iniciar simulacion con la matricula ingresada -->
            <button class="btn btn-primary" onclick="iniciarSimulacion()">
                <!-- &blacktriangleright; es la entidad HTML para un triangulo negro apuntando a la derecha (play) -->
                &blacktriangleright; INICIAR SIMULACION
            </button>
            <!-- Boton secundario: abrir modal para registrar un nuevo tirador -->
            <button class="btn btn-secondary" onclick="abrirModalRegistro()">
                + AGREGAR TIRADOR
            </button>
            <!-- Boton outline: acceder sin autenticacion (modo invitado) -->
            <button class="btn btn-outline" style="border-color: #ccc; color: #666;"
                    onclick="iniciarComoInvitado()">
                INICIAR COMO INVITADO
            </button>

            <!-- Separador visual entre grupos de botones -->
            <hr class="divider">

            <!-- Boton outline: enlace al panel de administracion (Admin.h) -->
            <button class="btn btn-outline" onclick="window.location.href='/admin'">
                <!-- &gear; es la entidad HTML para un engranaje (configuracion) -->
                &gear; PANEL DE INFORMACION Y RED
            </button>
        </div>
    </main>

    <!-- ============================================================
         MODAL DE REGISTRO DE TIRADOR (Ventana emergente)
         ============================================================ -->
    <div id="modalRegistro" class="modal-overlay">
        <div class="modal-box">
            <!-- Boton para cerrar el modal (X en la esquina superior derecha) -->
            <button class="modal-close" onclick="cerrarModalRegistro()">&times;</button>
            <!-- &times; es la entidad HTML para una X grande -->
            <div class="modal-title">REGISTRO DE TIRADOR</div>

            <!-- Campo: Matricula del nuevo tirador -->
            <div class="form-group">
                <label>Matricula</label>
                <input type="text" id="nuevaMatricula" placeholder="Ej: D1234567"
                       autocomplete="off" maxlength="16">
            </div>
            <!-- Campo: Grado y nombre completo del nuevo tirador -->
            <div class="form-group">
                <label>Grado y Nombre</label>
                <input type="text" id="nuevoNombre" placeholder="Ej: Tte. I.C.E. Ramirez"
                       autocomplete="off" maxlength="64">
                <!-- maxlength="64": maximo 64 caracteres para nombre completo -->
            </div>

            <!-- Boton para guardar el nuevo tirador y seleccionarlo -->
            <button class="btn btn-secondary" onclick="guardarTirador()">
                GUARDAR Y SELECCIONAR
            </button>
        </div>
    </div>

    <!-- ============================================================
         JAVASCRIPT: Logica de la pagina
         ============================================================ -->
    <script>
        // ============================================================
        //  CONFIGURACION WEBSOCKET
        // ============================================================
        // Construir la URL del WebSocket usando el hostname actual y puerto 81
        // window.location.hostname obtiene la IP o dominio del ESP32
        // Ejemplo: ws://192.168.1.100:81/
        const wsUrl = `ws://${window.location.hostname}:81/`;
        let websocket = null;
        // Variable global para almacenar la instancia del WebSocket

        /**
         * Inicializa la conexion WebSocket con reintento automatico.
         * Intenta conectar al ESP32 y si falla, reintenta cada 2 segundos.
         */
        function conectarWebSocket() {
            // Crear nueva instancia de WebSocket apuntando al ESP32
            websocket = new WebSocket(wsUrl);

            // Evento: Conexion establecida exitosamente
            websocket.onopen = function() {
                // Anadir clase 'conectado' al badge para cambiar colores a verde
                document.getElementById('indicadorConexion').classList.add('conectado');
                // Cambiar el texto del estado a "CONECTADO"
                document.getElementById('textoConexion').textContent = 'CONECTADO AL FX-05';
                console.log('[WS] Conexion establecida');
            };

            // Evento: Conexion cerrada (por error, timeout o reinicio del ESP32)
            websocket.onclose = function() {
                // Quitar clase 'conectado' para volver a colores de desconectado (rojo)
                document.getElementById('indicadorConexion').classList.remove('conectado');
                // Cambiar texto a "DESCONECTADO"
                document.getElementById('textoConexion').textContent = 'DESCONECTADO DEL FX-05';
                console.log('[WS] Conexion cerrada. Reintentando en 2s...');
                // Reintentar conexion despues de 2 segundos (reconexion automatica)
                setTimeout(conectarWebSocket, 2000);
            };

            // Evento: Error en la conexion WebSocket
            websocket.onerror = function(error) {
                console.error('[WS] Error:', error);
            };
        }

        // ============================================================
        //  GESTION DE ERRORES EN FORMULARIO
        // ============================================================

        /**
         * Aplica el estilo de error al campo de matricula y muestra el mensaje.
         * Se llama cuando la matricula ingresada no esta registrada.
         */
        function mostrarError() {
            // Anadir clase 'input-error' para poner borde rojo y fondo rosado
            document.getElementById('campoMatricula').classList.add('input-error');
            // Mostrar el div de mensaje de error (cambiar display de 'none' a 'block')
            document.getElementById('mensajeError').style.display = 'block';
        }

        /**
         * Quita el estilo de error del campo de matricula y oculta el mensaje.
         * Se llama automaticamente cuando el usuario empieza a escribir (oninput).
         */
        function limpiarError() {
            // Quitar clase 'input-error' para restaurar el estilo normal
            document.getElementById('campoMatricula').classList.remove('input-error');
            // Ocultar el div de mensaje de error
            document.getElementById('mensajeError').style.display = 'none';
        }

        // ============================================================
        //  ACCIONES PRINCIPALES (Iniciar simulacion, invitado, registro)
        // ============================================================

        /**
         * Valida la matricula ingresada y redirige al dashboard de simulacion.
         * Verifica que la matricula exista en el sistema (precargada o registrada en sesion).
         * Si es valida, notifica al servidor via WebSocket y redirige a /simulacion.
         */
        function iniciarSimulacion() {
            // Obtener el valor del campo de matricula y limpiarlo (trim + mayusculas)
            const inputMatricula = document.getElementById('campoMatricula');
            const matricula = inputMatricula.value.trim().toUpperCase();

            // Array de matriculas validas: la precargada del autor + la registrada en esta sesion
            const matriculasRegistradas = [
                'D6205141',  // Matricula del Tte. Pas. I.C.E. Jonatan Jazael Ramirez Alarcon (precargada)
                sessionStorage.getItem('tiradorMatricula')  // Matricula registrada temporalmente en esta sesion
            ];

            // Verificar si la matricula ingresada esta en la lista de validas
            if (matricula !== '' && matriculasRegistradas.includes(matricula)) {
                // Notificar al servidor ESP32 via WebSocket que un tirador se autentico
                if (websocket && websocket.readyState === WebSocket.OPEN) {
                    websocket.send('MATRICULA:' + matricula);
                }

                // Guardar datos del tirador en sessionStorage (persiste durante la sesion del navegador)
                sessionStorage.setItem('tiradorMatricula', matricula);
                // Si es la matricula precargada, guardar tambien el nombre
                if (matricula === 'D6205141') {
                    sessionStorage.setItem('tiradorNombre', 'Tte. I.C.E. Jonatan J. Ramirez A.');
                }

                // Redirigir al dashboard de simulacion (Simulacion.h)
                window.location.href = '/simulacion';
            } else {
                // Matricula no valida: mostrar error visual
                mostrarError();
            }
        }

        /**
         * Inicia sesion como invitado sin autenticacion.
         * No requiere matricula, permite acceder al simulador sin registro.
         */
        function iniciarComoInvitado() {
            // Notificar al servidor via WebSocket
            if (websocket && websocket.readyState === WebSocket.OPEN) {
                websocket.send('MATRICULA:INVITADO');
            }
            // Guardar datos de invitado en sessionStorage
            sessionStorage.setItem('tiradorNombre', 'INVITADO');
            sessionStorage.setItem('tiradorMatricula', 'S/N');  // S/N = Sin Numero
            // Redirigir al dashboard de simulacion
            window.location.href = '/simulacion';
        }

        // ============================================================
        //  MODAL DE REGISTRO (Abrir, cerrar, guardar nuevo tirador)
        // ============================================================

        /**
         * Muestra el modal de registro de tirador.
         * Cambia el display del overlay a 'flex' para centrar el modal.
         */
        function abrirModalRegistro() {
            document.getElementById('modalRegistro').style.display = 'flex';
        }

        /**
         * Oculta el modal de registro de tirador.
         * Cambia el display del overlay a 'none'.
         */
        function cerrarModalRegistro() {
            document.getElementById('modalRegistro').style.display = 'none';
        }

        /**
         * Registra un nuevo tirador y lo almacena en sessionStorage.
         * Valida que ambos campos esten llenos, notifica al servidor via WebSocket,
         * guarda los datos en sesion y actualiza el formulario principal.
         */
        function guardarTirador() {
            // Obtener y limpiar los valores de los campos del modal
            const nuevaMatricula = document.getElementById('nuevaMatricula').value.trim().toUpperCase();
            const nuevoNombre    = document.getElementById('nuevoNombre').value.trim();

            // Validacion: ambos campos son obligatorios
            if (!nuevaMatricula || !nuevoNombre) {
                alert('Por favor, llene todos los campos.');
                return; // Detener la funcion si falta algun campo
            }

            // Notificar al servidor ESP32 via WebSocket sobre el nuevo tirador
            if (websocket && websocket.readyState === WebSocket.OPEN) {
                websocket.send('NUEVO_TIRADOR:' + nuevaMatricula + '|' + nuevoNombre);
            }

            // Guardar los datos del nuevo tirador en sessionStorage (persiste durante la sesion)
            sessionStorage.setItem('tiradorMatricula', nuevaMatricula);
            sessionStorage.setItem('tiradorNombre', nuevoNombre);
            // Actualizar el campo de matricula principal con la nueva matricula
            document.getElementById('campoMatricula').value = nuevaMatricula;

            // Limpiar posibles errores previos y cerrar el modal
            limpiarError();
            cerrarModalRegistro();
        }

        // ============================================================
        //  INICIALIZACION (Evento de carga de la pagina)
        // ============================================================

        // Agregar listener para ejecutar conectarWebSocket cuando el DOM este listo
        // 'load' se dispara cuando toda la pagina (HTML, CSS, imagenes) ha cargado completamente
        window.addEventListener('load', conectarWebSocket);
    </script>
</body>
</html>
)rawliteral";
