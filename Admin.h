// ============================================================
//  Admin.h — Panel de Administracion y Configuracion de Red
//
//  Descripcion:
//    Pagina HTML embebida en PROGMEM para el mantenimiento del
//    S.A.E.Ta. Permite visualizar informacion del sistema
//    (MAC, IP, RAM libre, uptime) y configurar la conexion WiFi.
//
//  Ruta: /admin
//  APIs:
//    GET  /api/sysinfo  -> JSON con datos del sistema
//    POST /api/setwifi  -> Guardar nuevas credenciales WiFi
// ============================================================

// Declaracion del array de caracteres que contiene todo el HTML embebido
// PROGMEM indica que se almacena en la memoria flash del ESP32 en lugar de RAM
// Esto ahorra valiosa memoria RAM (aprox 8KB en este caso)
// La macro R"rawliteral(...)rawliteral" permite escribir texto multilinea sin escapar caracteres especiales
const char admin_html[] PROGMEM = R"rawliteral(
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
    <title>S.A.E.T.A. &middot; Administracion</title>
    <!-- Titulo que aparece en la pestana del navegador -->
    <style>
        /* ============================================================
           VARIABLES CSS (Custom Properties / Tema del simulador)
           ============================================================ */
        :root {
            /* Variables de color definidas una sola vez y reutilizables */
            --color-navy:   #003B5C;
            /* Azul marino oscuro: color institucional principal (Escuela Militar) */
            --color-accent: #6E1C32;
            /* Rojo vino/borgona: color de acento para botones y elementos activos */
            --color-bg:     #f4f6f9;
            /* Gris muy claro: fondo general de la pagina */
            --color-text:   #333;
            /* Gris oscuro: color principal del texto para buena legibilidad */
        }

        /* ============================================================
           ESTILOS BASE
           ============================================================ */
        body {
            /* Fuente del sistema con fallback: Segoe UI (Windows), Tahoma (legacy), Geneva (Mac), Verdana (web), sans-serif (generico) */
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: var(--color-bg);
            /* Aplicar el color de fondo definido en las variables */
            margin: 0;
            /* Eliminar margen por defecto del navegador */
            padding: 20px;
            /* Espacio interno alrededor de todo el contenido */
            color: var(--color-text);
            /* Color del texto principal */
        }

        /* ============================================================
           CONTENEDOR PRINCIPAL (Tarjeta central)
           ============================================================ */
        .panel-container {
            max-width: 800px;
            /* Ancho maximo para que no se vea exageradamente ancho en pantallas grandes */
            margin: 0 auto;
            /* Centrar horizontalmente: margen automatico a izquierda y derecha */
            background: #fff;
            /* Fondo blanco para la tarjeta principal */
            border-radius: 8px;
            /* Esquinas redondeadas de 8px */
            box-shadow: 0 4px 15px rgba(0,0,0,0.1);
            /* Sombra suave: desplazamiento 0, 4px abajo, 15px de difuminado, 10% opacidad */
            overflow: hidden;
            /* Ocultar contenido que sobresalga de las esquinas redondeadas */
        }

        /* ============================================================
           ENCABEZADO (Header con titulo y version)
           ============================================================ */
        .header {
            background: var(--color-navy);
            /* Fondo azul marino institucional */
            color: white;
            /* Texto blanco para contraste */
            padding: 20px;
            /* Espacio interno de 20px */
            display: flex;
            /* Flexbox para alinear elementos horizontalmente */
            align-items: center;
            /* Centrar verticalmente los elementos del flex */
            justify-content: space-between;
            /* Separar titulo y version a los extremos */
        }

        .header h1 {
            margin: 0;
            /* Eliminar margen por defecto del h1 */
            font-size: 20px;
            /* Tamano de fuente del titulo */
            letter-spacing: 1px;
            /* Espaciado entre letras para elegancia */
        }

        .header .version-badge {
            font-size: 12px;
            /* Texto pequeno para la version */
            background: rgba(255,255,255,0.2);
            /* Fondo blanco semitransparente (20% opacidad) */
            padding: 4px 8px;
            /* Espacio interno reducido */
            border-radius: 4px;
            /* Esquinas ligeramente redondeadas */
        }

        /* ============================================================
           PESTANAS (Tabs de navegacion)
           ============================================================ */
        .tabs {
            display: flex;
            /* Flexbox para que los botones ocupen todo el ancho */
            background: #eef1f5;
            /* Fondo gris claro para la barra de pestanas */
            border-bottom: 2px solid #ddd;
            /* Linea divisoria inferior */
        }

        .tab-btn {
            flex: 1;
            /* Cada boton ocupa el mismo espacio (1 parte igual) */
            padding: 15px;
            /* Espacio interno de 15px */
            border: none;
            /* Sin borde por defecto */
            background: none;
            /* Sin fondo por defecto */
            font-weight: bold;
            /* Texto en negrita */
            color: #666;
            /* Gris medio para pestanas inactivas */
            cursor: pointer;
            /* Cambiar cursor a mano al pasar el mouse */
            transition: 0.3s;
            /* Transicion suave de 0.3 segundos para cambios de estado */
            font-size: 14px;
            /* Tamano de fuente de las pestanas */
        }

        .tab-btn.active {
            background: #fff;
            /* Fondo blanco para la pestana activa */
            color: var(--color-accent);
            /* Color de acento (rojo vino) para texto activo */
            border-bottom: 3px solid var(--color-accent);
            /* Linea inferior de color acento indicando activa */
        }

        .tab-btn:hover:not(.active) {
            background: #e4e8ec;
            /* Fondo gris claro al pasar el mouse sobre pestanas inactivas */
        }

        /* ============================================================
           CONTENIDO DE PESTANAS
           ============================================================ */
        .tab-content {
            padding: 30px;
            /* Espacio interno generoso para el contenido */
            display: none;
            /* Ocultar por defecto (solo la activa se muestra) */
        }

        .tab-content.active {
            display: block;
            /* Mostrar solo la pestana que tiene clase 'active' */
        }

        .tab-title {
            color: var(--color-navy);
            /* Titulo de seccion en azul marino */
            margin-top: 0;
            /* Eliminar margen superior para alineacion */
        }

        /* ============================================================
           GRID DE INFORMACION DEL SISTEMA
           ============================================================ */
        .info-grid {
            display: grid;
            /* Grid layout para organizar las tarjetas de info */
            grid-template-columns: 1fr 1fr;
            /* 2 columnas de igual ancho (1fr = 1 fraccion) */
            gap: 20px;
            /* Espacio de 20px entre tarjetas */
        }

        .info-card {
            background: #f9f9f9;
            /* Fondo gris muy claro para las tarjetas */
            padding: 15px;
            /* Espacio interno de 15px */
            border-left: 4px solid var(--color-navy);
            /* Barra de color azul marino a la izquierda (indicador visual) */
            border-radius: 4px;
            /* Esquinas ligeramente redondeadas */
        }

        .info-card label {
            display: block;
            /* Label como bloque (ocupa toda la linea) */
            font-size: 11px;
            /* Texto pequeno para etiquetas */
            color: #888;
            /* Gris claro para etiquetas secundarias */
            text-transform: uppercase;
            /* Convertir a mayusculas para estilo tecnico */
            margin-bottom: 5px;
            /* Espacio debajo de la etiqueta */
            font-weight: bold;
            /* Etiquetas en negrita */
        }

        .info-card .valor {
            font-size: 16px;
            /* Tamano de fuente del valor principal */
            font-family: 'Consolas', 'Courier New', monospace;
            /* Fuente monoespaciada para datos tecnicos (MAC, IP, RAM) */
            color: var(--color-navy);
            /* Color azul marino para los valores */
            font-weight: bold;
            /* Valores en negrita */
            word-break: break-all;
            /* Romper palabras largas (como MAC addresses) para evitar desbordamiento */
        }

        .info-card .valor-success {
            color: #248a3d;
            /* Verde oscuro para indicar estado OK/exitoso */
        }

        /* ============================================================
           FORMULARIOS (Inputs y selects)
           ============================================================ */
        .form-group {
            margin-bottom: 20px;
            /* Espacio entre grupos de formulario */
        }

        .form-group label {
            display: block;
            /* Label como bloque */
            font-size: 12px;
            /* Tamano pequeno para etiquetas de formulario */
            font-weight: bold;
            /* Etiquetas en negrita */
            margin-bottom: 8px;
            /* Espacio entre etiqueta y campo */
            color: var(--color-navy);
            /* Color azul marino para etiquetas */
            text-transform: uppercase;
            /* Mayusculas para estilo tecnico/militar */
        }

        .form-group input,
        .form-group select {
            width: 100%;
            /* Ocupar todo el ancho disponible */
            padding: 10px;
            /* Espacio interno de 10px */
            border: 1px solid #ccc;
            /* Borde gris claro */
            border-radius: 4px;
            /* Esquinas redondeadas */
            font-size: 14px;
            /* Tamano de fuente legible */
            box-sizing: border-box;
            /* El padding no aumenta el ancho total (incluye border y padding) */
        }

        .form-group input:focus,
        .form-group select:focus {
            outline: none;
            /* Eliminar el contorno azul por defecto del navegador */
            border-color: var(--color-navy);
            /* Borde azul marino cuando el campo tiene foco */
        }

        /* ============================================================
           BOTON GUARDAR
           ============================================================ */
        .btn-guardar {
            background: var(--color-accent);
            /* Fondo rojo vino (color de acento) */
            color: white;
            /* Texto blanco */
            border: none;
            /* Sin borde */
            padding: 12px 20px;
            /* Espacio interno generoso */
            border-radius: 4px;
            /* Esquinas redondeadas */
            cursor: pointer;
            /* Cursor de mano */
            font-weight: bold;
            /* Texto en negrita */
            width: 100%;
            /* Ocupar todo el ancho */
            font-size: 14px;
            /* Tamano de fuente */
            transition: opacity 0.3s;
            /* Transicion suave de opacidad al hover */
            text-transform: uppercase;
            /* Mayusculas para estilo de boton de accion */
        }

        .btn-guardar:hover {
            opacity: 0.9;
            /* Reducir opacidad ligeramente al pasar el mouse */
        }

        /* ============================================================
           SECCION IP ESTATICA (Oculta por defecto)
           ============================================================ */
        #seccionIPestatica {
            display: none;
            /* Oculta por defecto (se muestra via JavaScript cuando se selecciona IP estatica) */
            background: #f4f6f9;
            /* Fondo gris claro para diferenciar la seccion */
            padding: 15px;
            /* Espacio interno */
            border-radius: 4px;
            /* Esquinas redondeadas */
            margin-bottom: 20px;
            /* Espacio debajo de la seccion */
        }

        #seccionIPestatica .form-group:last-child {
            margin-bottom: 0;
            /* Eliminar margen del ultimo grupo para evitar doble espacio */
        }

        /* ============================================================
           INSTRUCCIONES
           ============================================================ */
        .instrucciones {
            font-size: 13px;
            /* Texto ligeramente mas pequeno que el normal */
            color: #666;
            /* Gris medio para texto informativo */
            margin-bottom: 20px;
            /* Espacio debajo de las instrucciones */
            line-height: 1.5;
            /* Interlineado de 1.5 para mejor legibilidad */
        }

        /* ============================================================
           NAVEGACION (Volver al inicio)
           ============================================================ */
        .nav-back {
            display: inline-block;
            /* Elemento en linea pero con propiedades de bloque */
            margin-bottom: 15px;
            /* Espacio debajo del enlace */
            color: var(--color-navy);
            /* Color azul marino */
            text-decoration: none;
            /* Sin subrayado por defecto */
            font-size: 14px;
            /* Tamano de fuente */
            font-weight: bold;
            /* Texto en negrita */
        }

        .nav-back:hover {
            text-decoration: underline;
            /* Subrayar al pasar el mouse */
        }

        .nav-container {
            max-width: 800px;
            /* Mismo ancho maximo que el panel principal */
            margin: 0 auto;
            /* Centrar horizontalmente */
        }
    </style>
</head>
<body>

    <!-- ============================================================
         NAVEGACION: Enlace para volver a la pagina principal
         ============================================================ -->
    <div class="nav-container">
        <a href="/" class="nav-back">&larr; Volver al Acceso Principal</a>
        <!-- &larr; es la entidad HTML para la flecha hacia la izquierda -->
    </div>

    <!-- ============================================================
         PANEL PRINCIPAL: Contenedor de todo el contenido
         ============================================================ -->
    <div class="panel-container">

        <!-- ============================================================
             ENCABEZADO: Titulo y version del sistema
             ============================================================ -->
        <div class="header">
            <h1>S.A.E.T.A. | Panel de Mantenimiento</h1>
            <span class="version-badge">v2.0 (FX-05)</span>
        </div>

        <!-- ============================================================
             PESTANAS: Navegacion entre secciones
             ============================================================ -->
        <div class="tabs">
            <button class="tab-btn active" onclick="cambiarPestana(event, 'infoTab')">
                <!-- &#9881; es el emoji/simbolo de engranaje (configuracion) -->
                &#9881; Informacion del Circuito
            </button>
            <button class="tab-btn" onclick="cambiarPestana(event, 'netTab')">
                <!-- &#127760; es el emoji del globo terraqueo (red/internet) -->
                &#127760; Configuracion de Red
            </button>
        </div>

        <!-- ============================================================
             PESTANA 1: Informacion del sistema (Hardware ESP32)
             ============================================================ -->
        <div id="infoTab" class="tab-content active">
            <!-- active: esta pestana se muestra por defecto al cargar -->
            <h3 class="tab-title">Estado del Hardware (ESP32)</h3>
            <div class="info-grid">
                <!-- Tarjeta 1: Modelo del microcontrolador -->
                <div class="info-card">
                    <label>Microcontrolador</label>
                    <div class="valor">ESP32-WROOM-32</div>
                    <!-- Modelo fijo del ESP32 usado en el simulador -->
                </div>
                <!-- Tarjeta 2: Direccion MAC (se carga dinamicamente via JS) -->
                <div class="info-card">
                    <label>Direccion MAC</label>
                    <div class="valor" id="sysMac">Cargando...</div>
                    <!-- ID sysMac: se actualiza con fetch a /api/sysinfo -->
                </div>
                <!-- Tarjeta 3: IP asignada (se carga dinamicamente) -->
                <div class="info-card">
                    <label>Direccion IP Actual</label>
                    <div class="valor" id="sysIp">Cargando...</div>
                    <!-- ID sysIp: IP local asignada por DHCP -->
                </div>
                <!-- Tarjeta 4: Memoria RAM libre (se carga dinamicamente) -->
                <div class="info-card">
                    <label>Memoria RAM Libre</label>
                    <div class="valor" id="sysRam">Cargando...</div>
                    <!-- ID sysRam: bytes de RAM disponibles en el ESP32 -->
                </div>
                <!-- Tarjeta 5: Tiempo de actividad (se carga dinamicamente) -->
                <div class="info-card">
                    <label>Uptime (Tiempo Encendido)</label>
                    <div class="valor" id="sysUptime">Cargando...</div>
                    <!-- ID sysUptime: tiempo desde el encendido del ESP32 -->
                </div>
                <!-- Tarjeta 6: Estado del sistema de archivos (estatico) -->
                <div class="info-card">
                    <label>Estado del Archivo CSV</label>
                    <div class="valor valor-success">OK (LittleFS)</div>
                    <!-- valor-success: verde indicando que todo funciona correctamente -->
                </div>
            </div>
        </div>

        <!-- ============================================================
             PESTANA 2: Configuracion de red WiFi
             ============================================================ -->
        <div id="netTab" class="tab-content">
            <h3 class="tab-title">Asignacion de Red Local (WLAN)</h3>
            <p class="instrucciones">
                Ingrese los datos de la nueva red a la que desea enlazar el simulador.
                El equipo se reiniciara para aplicar los cambios.
            </p>

            <!-- Campo: SSID (nombre de la red WiFi) -->
            <div class="form-group">
                <label>Nombre de la Red (SSID)</label>
                <input type="text" id="wifiSsid" placeholder="Ej: INFINITUM_1234" maxlength="32">
                <!-- type="text": texto plano visible -->
                <!-- maxlength="32": maximo 32 caracteres (limite del SSID WiFi) -->
            </div>

            <!-- Campo: Contrasena de la red WiFi -->
            <div class="form-group">
                <label>Contrasena</label>
                <input type="password" id="wifiPass" placeholder="Contrasena de la red" maxlength="64">
                <!-- type="password": oculta los caracteres con asteriscos/puntos -->
                <!-- maxlength="64": maximo 64 caracteres (limite WPA2) -->
            </div>

            <!-- Campo: Modo de asignacion IP (DHCP vs Estatica) -->
            <div class="form-group">
                <label>Modo de Asignacion IP</label>
                <select id="ipMode" onchange="toggleIPestatica()">
                    <!-- onchange: ejecuta funcion cuando cambia la seleccion -->
                    <option value="dhcp">Automatico (DHCP)</option>
                    <!-- DHCP: el router asigna IP automaticamente -->
                    <option value="static">Manual (IP Estatica)</option>
                    <!-- Estatica: el usuario define IP, mascara y gateway -->
                </select>
            </div>

            <!-- ============================================================
                 SECCION IP ESTATICA (Oculta por defecto, se muestra al seleccionar estatica)
                 ============================================================ -->
            <div id="seccionIPestatica">
                <div class="form-group">
                    <label>Direccion IP Fija</label>
                    <input type="text" id="ipFija" placeholder="192.168.1.100">
                    <!-- Placeholder con ejemplo de IP tipica de redes domesticas -->
                </div>
                <div class="form-group">
                    <label>Mascara de Subred</label>
                    <input type="text" id="ipMask" placeholder="255.255.255.0">
                    <!-- Mascara /24 (CIDR) para redes domesticas estandar -->
                </div>
                <div class="form-group">
                    <label>Puerta de Enlace (Gateway)</label>
                    <input type="text" id="ipGate" placeholder="192.168.1.254">
                    <!-- Gateway tipico: router/modem de la red -->
                </div>
            </div>

            <!-- Boton de accion: guardar configuracion y reiniciar -->
            <button class="btn-guardar" onclick="guardarRed()">
                Guardar y Reiniciar Equipo
            </button>
        </div>

    </div>

    <!-- ============================================================
         JAVASCRIPT: Logica de la pagina
         ============================================================ -->
    <script>
        // ============================================================
        //  GESTION DE PESTANAS (Tab Switching)
        // ============================================================

        /**
         * Cambia la pestana activa mostrando el contenido correspondiente.
         * @param {Event} evento - El evento click del boton.
         * @param {string} nombrePestana - ID del div de contenido a mostrar.
         */
        function cambiarPestana(evento, nombrePestana) {
            // Obtener todos los elementos con clase 'tab-content' (los divs de contenido)
            const contenidos = document.getElementsByClassName('tab-content');
            // Recorrer todos y quitar la clase 'active' para ocultarlos
            for (let i = 0; i < contenidos.length; i++) {
                contenidos[i].classList.remove('active');
            }

            // Obtener todos los botones de pestana
            const botones = document.getElementsByClassName('tab-btn');
            // Recorrer todos y quitar la clase 'active' para desactivar el estilo
            for (let i = 0; i < botones.length; i++) {
                botones[i].classList.remove('active');
            }

            // Activar la pestana seleccionada: mostrar su contenido
            document.getElementById(nombrePestana).classList.add('active');
            // Activar el estilo del boton que fue clickeado
            evento.currentTarget.classList.add('active');
        }

        // ============================================================
        //  FORMULARIO DE RED (Mostrar/ocultar campos de IP estatica)
        // ============================================================

        /**
         * Muestra u oculta los campos de IP estatica segun la seleccion del usuario.
         * Se ejecuta automaticamente cuando cambia el select de 'ipMode'.
         */
        function toggleIPestatica() {
            // Obtener el valor actual del select (dhcp o static)
            const modo = document.getElementById('ipMode').value;
            // Obtener la seccion de campos de IP estatica
            const seccion = document.getElementById('seccionIPestatica');
            // Mostrar si es 'static', ocultar si es 'dhcp'
            seccion.style.display = (modo === 'static') ? 'block' : 'none';
        }

        /**
         * Valida los campos del formulario y envia la configuracion WiFi al ESP32.
         * Hace una peticion POST a /api/setwifi con los datos del formulario.
         */
        function guardarRed() {
            // Obtener y limpiar (trim) el valor del SSID
            const ssid = document.getElementById('wifiSsid').value.trim();
            // Obtener la contrasena (sin trim para no perder espacios si los hay)
            const pass = document.getElementById('wifiPass').value;

            // Validacion: el SSID no puede estar vacio
            if (!ssid) {
                alert('Debe ingresar un SSID.');
                return; // Detener la funcion si no hay SSID
            }

            // Construir el payload en formato x-www-form-urlencoded
            // encodeURIComponent codifica caracteres especiales para URL segura
            const payload = 'ssid=' + encodeURIComponent(ssid) + '&pass=' + encodeURIComponent(pass);

            // Confirmacion antes de proceder (el reinicio desconectara al usuario)
            const confirmar = confirm(
                'El sistema guardara la configuracion y se reiniciara. ' +
                'Debera buscar la nueva IP asignada.\n\nDesea continuar?'
            );

            // Si el usuario cancela, detener la funcion
            if (!confirmar) return;

            // Enviar la peticion POST al endpoint /api/setwifi
            fetch('/api/setwifi', {
                method: 'POST',                           // Metodo HTTP POST
                headers: {
                    'Content-Type': 'application/x-www-form-urlencoded'
                    // Indicar que el cuerpo esta en formato formulario URL-encoded
                },
                body: payload                             // Datos del formulario codificados
            })
            .then(() => {
                // Si la peticion fue exitosa (aunque el ESP32 se reinicie)
                alert('Comando enviado. El ESP32 se esta reiniciando...');
            })
            .catch(error => {
                // Si hubo error de red (timeout, conexion perdida, etc.)
                console.error('Error al guardar red:', error);
                alert('Error al enviar la configuracion. Intente de nuevo.');
            });
        }

        // ============================================================
        //  CARGA DE DATOS DEL SISTEMA (Desde la API REST)
        // ============================================================

        /**
         * Obtiene la informacion del sistema desde el ESP32 via API REST.
         * Hace un fetch a /api/sysinfo y actualiza los campos de la pagina.
         * Se ejecuta automaticamente cuando la pagina termina de cargar.
         */
        function cargarInformacionSistema() {
            // Hacer peticion GET al endpoint de informacion del sistema
            fetch('/api/sysinfo')
                .then(respuesta => {
                    // Verificar que la respuesta HTTP sea exitosa (codigo 200-299)
                    if (!respuesta.ok) {
                        throw new Error('Error HTTP: ' + respuesta.status);
                    }
                    // Convertir la respuesta a objeto JSON
                    return respuesta.json();
                })
                .then(datos => {
                    // Actualizar cada campo con los datos recibidos del ESP32
                    // datos.mac: direccion MAC del ESP32
                    document.getElementById('sysMac').textContent     = datos.mac     || 'N/D';
                    // datos.ip: direccion IP local asignada
                    document.getElementById('sysIp').textContent      = datos.ip      || 'N/D';
                    // datos.ram: bytes de memoria RAM libre (convertidos a string con unidad)
                    document.getElementById('sysRam').textContent     = (datos.ram ? datos.ram + ' bytes' : 'N/D');
                    // datos.uptime: tiempo de actividad en minutos
                    document.getElementById('sysUptime').textContent  = datos.uptime  || 'N/D';
                })
                .catch(error => {
                    // Si falla la conexion o el parseo del JSON
                    console.error('Error cargando informacion del sistema:', error);
                    // Mostrar mensaje de error en todos los campos
                    document.getElementById('sysMac').textContent     = 'Error de conexion';
                    document.getElementById('sysIp').textContent      = 'Error de conexion';
                    document.getElementById('sysRam').textContent     = 'Error de conexion';
                    document.getElementById('sysUptime').textContent  = 'Error de conexion';
                });
        }

        // ============================================================
        //  INICIALIZACION (Evento de carga de la pagina)
        // ============================================================

        // Agregar listener para ejecutar cargarInformacionSistema cuando el DOM este listo
        // 'load' se dispara cuando toda la pagina (HTML, CSS, imagenes) ha cargado completamente
        window.addEventListener('load', cargarInformacionSistema);
    </script>

</body>
</html>
)rawliteral";
