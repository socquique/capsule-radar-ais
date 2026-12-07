# Fuentes AIS después de aisstream (investigado el 3-dic-2026)

Estado (7-dic-2026): Pelyr sigue sin contestar. Elegido el plan B: receptor local como fuente principal y Open Waters (`/v1/stream`, sin clave) como segunda, ya en el firmware (rama `feed-openwaters`). Pelyr entraría como tercera fuente si confirma la cobertura.

Estado (3-dic-2026): correo enviado a Pelyr, sin respuesta todavía. Ya hechos en el firmware: quitar el reinicio, el sondeo HTTP y el receptor local AIS-catcher. Pelyr no está programado. Probado en una 1.75 con un receptor simulado: barcos, clave, límite, nombre `.local`, portal, actualización por WiFi, y 80 minutos seguidos con un corte de 4 sin reinicios ni pérdida de memoria. Falta un AIS-catcher real.

## Conclusión

- **Ninguna fuente está comprobada para todo el mundo.** Gratis, sin receptor propio y con cobertura mundial demostrada no hay ninguna.
- **Recomendación: Pelyr**, por HTTPS cada 60 s, con la clave gratuita de cada usuario. Probada con clave el 3-dic: hay barcos en Dénia y en el San Lorenzo. **Condición pendiente:** que Pelyr confirme que esa cobertura sigue después del 1-ene, porque parte de sus datos parece venir de AISHub (ver «Prueba con clave»).
- **Plan B: receptor propio con AIS-catcher** en la red local. Es la única opción que no depende de que nadie siga pagando un servidor.
- **No elegir Open Waters como fuente única**, aunque sea el cambio más fácil: pierde AISHub antes del 1-ene y aisstream el 31-dic.

## Plazos

| Fecha | Qué pasa | Fuente |
|---|---|---|
| Ya | aisstream no admite altas ni claves nuevas | https://aisstream.io/ |
| 15-dic-2026 (objetivo) | Open Waters deja de servir datos de AISHub | https://github.com/openwatersio/aiscast/issues/318 |
| 31-dic-2026 UTC | Cierra aisstream | https://aisstream.io/documentation |
| 1-ene-2027 | AISHub prohíbe a todos sus miembros pasar posiciones a terceros | https://www.aishub.net/terms |

## Comparación

| Fuente | Gratis | Receptor propio | Zona | Consulta y frecuencia | Nav / tipo / clase B | Veredicto |
|---|---|---|---|---|---|---|
| **Pelyr** (Dr. Zürner GmbH, Austria) | Sí, no comercial, con cuenta | No | No la publica; con barcos en las 5 zonas probadas | Caja. HTTPS 2/min por cuenta, hasta 1.000 barcos; o WebSocket | Sí / sí / sí | Recomendada si confirma la cobertura de 2027 |
| **AIS-catcher local** | Sí (software libre) | Sí | Lo que oiga la antena | Punto + radio o caja, sin límite propio, HTTP | Sí / sí / sí | Plan B |
| **API comunitaria de aiscatcher.org** | Sí | Sí, 2 semanas enviando y revisión semanal | Red de 1.334 estaciones | Caja de 4° máx., 30 llamadas/h | Sí / sí / sí | Extra para quien tenga receptor; mismo formato que el local |
| **AISHub** | Sí | Sí: 10 barcos y 90 % de actividad de media en 7 días | Mundial costera | Caja, 1/min | Sí / sí / no lleva campo de clase | Solo para dueños de estación |
| **Open Waters** | Sí, incluso sin clave (no comercial) | No | Noruega, Finlandia y voluntarios desde enero | Caja. WebSocket o HTTPS 120/min | Sí / sí / sí | Útil solo en esas zonas |
| **Digitraffic** (Finlandia) | Sí, sin cuenta, CC BY 4.0 | No | Aguas finlandesas | Punto + radio o MQTT; nombre y tipo en otra llamada | Sí / sí / sin comprobar | Ya va dentro de Pelyr y Open Waters |
| **BarentsWatch** (Noruega) | Sí, con cuenta y cliente OAuth | No | Aguas noruegas | API en vivo | Sin barcos de recreo de menos de 45 m ni pesqueros de menos de 15 m | Igual |
| **OpenSeaFeed** | Sí | No | Sin comprobar | WebSocket tipo aisstream | Según su web | Descartada: su servidor no respondió en 60 s y el repo lleva parado desde el 31-ago |
| **VesselAPI** | 150 llamadas/mes | No | Sin comprobar | Caja; WebSocket solo de pago | Sin comprobar | Descartada: 5 llamadas al día; mostrar datos a usuarios exige permiso |
| **VesselFinder** | No: desde 175 € por 5.000 créditos, 1 por barco | No | Costera mundial | Caja | Sí | Descartada por precio |
| **Datalastic** | No: de pago (199 €/mes según Open Waters) | No | Sin comprobar | REST | Sin comprobar | Descartada |
| **aprs.fi** | Sí | No | Voluntarios | Su API documenta la consulta por nombre de estación, no por zona | — | No sirve para un radar |

Sin verificar, porque no pude leer sus condiciones: Marinesia (anuncia una clave de prueba gratuita con 5 peticiones/min y consulta por zona), MyShipTracking (403), AISFriends (403), Kpler/MarineTraffic. El AIS danés lo describe Open Waters como archivo diario con tres días de retraso. No encontré ninguna fuente pública en vivo del gobierno de Canadá.

## Qué se ha medido

Open Waters, 3-dic-2026 hacia las 11:40-11:50 UTC, sin cuenta:

- 49.252 barcos activos. Por fuente, con repetidos: AISHub 39.046, aisstream 24.279, voluntarios unos 8.050, Noruega 3.897, Finlandia 684. Sin AISHub ni aisstream quedan **como mucho unos 12.600, la cuarta parte**.
- Dénia: 1 barco a menos de 10 nm, 2 a 20 nm y 22 a 40 nm. **Todos venían de AISHub o aisstream.** El voluntario activo más cercano está a unas 110 nm.
- San Lorenzo (46.44283, -72.34720): 0 barcos a menos de 20 nm y 18 a 40 nm. También todos de AISHub o aisstream. El hueco de ese usuario parece falta de receptor cercano, no la anchura del río.
- WebSocket `/v1/stream` probado sin clave: unos 800 bytes por mensaje, con clase B (`StandardClassBPositionReport`).

Los barcos se asignan a la última fuente que los oyó, así que el reparto por zona es una foto, no una media.

Pelyr: `api.pelyr.com` y `stream.pelyr.com` responden (401 sin clave) y aceptan TLS 1.2.

### Prueba con clave de Pelyr (3-dic-2026, plan Free)

| Zona | 10 nm | 20 nm | 40 nm | Respuesta |
|---|---|---|---|---|
| Dénia | 1 | 3 | 22 | 98 KB, 218 barcos |
| San Lorenzo | 0 | 0 | 18 | 11 KB, 24 barcos |
| Valencia | 195 | 227 | 249 | 114 KB, 254 barcos |
| Róterdam | 84 | 272 | 871 (lista recortada) | 452 KB, 995 barcos |

Son unos 450 bytes por barco, 2 minutos de antigüedad mediana y menos de 1,5 s por respuesta. Nombre, tipo y estado en casi todos.

Comparación barco a barco con Open Waters, que sí dice la fuente de cada posición:

- **Casi la misma flota:** Pelyr tenía 770 de los 776 barcos de Open Waters en cuatro zonas (Valencia/Dénia, San Lorenzo/Montreal, Barcelona, Sídney), y 38 más.
- **La clase B sale, pero mal etiquetada.** Los 87 barcos de clase B de las tres zonas de España y Canadá llegan como mensaje tipo 1 y estado 15. Es lo esperable de un volcado sin campo de clase, como el de AISHub. En Sídney sí hay clase B de verdad (tipos 18 y 19), señal de receptores propios.
- **Hora idéntica al segundo con las posiciones de AISHub:** Sídney 53 de 57 y Barcelona 91 de 128, pero Valencia/Dénia 25 de 108 y San Lorenzo/Montreal 0 de 14. En Canadá coincidieron 10 de 38 con aisstream.

Conclusión: es muy probable que Pelyr use AISHub en parte; en Dénia y Canadá no queda demostrado cuál es la fuente. Aunque lo sea, podría tener permiso propio. Solo Pelyr puede aclararlo.

## Pelyr: condiciones que nos afectan

Leídas en https://pelyr.com/stream-terms (v2.3, 21-nov-2026) y https://pelyr.com/pelyr-data-license.

- Uso gratuito solo no comercial. Cada usuario necesita su cuenta y su clave; no se puede compartir una ni poner un proxy. Encaja con cómo funciona hoy el aparato.
- Hay que mostrar donde se vean los datos: «AIS data from Pelyr (pelyr.com), Pelyr Data Licence 2.0», más los créditos de Noruega y Finlandia cuando toquen. No vale solo en el código.
- Aviso de que no sirve para navegar.
- La clave no puede ir en la URL ni en un repositorio: cabecera `Authorization: Bearer`.
- **Riesgo:** pueden cambiar o cerrar el plan gratuito cuando quieran. El 24-nov-2026 ya lo recortaron por costes. Tampoco dicen qué parte de sus datos depende de terceros, y podría afectarles lo mismo de AISHub.
- MakerWorld: si el modelo genera ingresos, la frontera de «no comercial» no está clara. Conviene preguntar a hello@pelyr.com antes de publicar.

### Por qué HTTPS y no su WebSocket

En el WebSocket, una suscripción por zona no trae nombres ni tipo de barco: hay que pedirlos por MMSI, con un tope de 50 por cuenta. `GET /v1/vessels?bbox=oeste,sur,este,norte&max=100` devuelve posición, estado, tipo, nombre, destino y medidas en una sola respuesta. Medido: unos 450 bytes por barco, unos 45 KB con 100 barcos. Cabe en PSRAM.

## Qué se pierde respecto a aisstream

- Posiciones cada 60 s en vez de cada pocos segundos. Las estelas tendrán menos puntos.
- Garantía de cobertura: no la hay hasta que Pelyr conteste y se repita la prueba en enero.
- Hay que crear otra cuenta y cambiar la clave. Los aparatos ya instalados necesitan volver a grabarse.

Se gana clase B (issue 3) y que los barcos salgan con nombre y tipo desde la primera consulta.

## Cambios en el firmware

1. `ais_client`: cambiar el WebSocket por consultas HTTPS periódicas, manteniendo `snapshot()` y la tabla por MMSI. Parseo en PSRAM. Reutilizar la conexión TLS. Respetar `Retry-After`.
2. Usar la hora de cada posición (`ts`) para caducar barcos: ahora se usa la hora de llegada, y Pelyr puede devolver posiciones antiguas.
3. Filtrar lo que no es barco (boyas, estaciones base) por el formato del MMSI.
4. `main.cpp`, `ais_task`: **hoy reinicia el aparato si pasa 180 s con WiFi y sin WebSocket.** Desde el 31-dic se reiniciará cada tres minutos, y por el código ya lo hace cualquier aparato sin clave. Hay que quitarlo o limitarlo aunque no se cambie de fuente.
5. Portal WiFi: el campo de la clave admite 48 caracteres. La de Pelyr pasa de 48 (`pk_` + 43 + `_` + control).
6. Créditos visibles en pantalla y aviso de no navegación.
7. Para el plan B: un segundo origen `http://<ip>:<puerto>/api/v1/vessels?near=lat,lon&radius_nm=R`, sin TLS, con clave opcional. Los nombres de campo cambian (`speed_kn`, `course_deg`) y el estado llega como texto.

## Cambios en la web de configuración

- Selector «Fuente»: Pelyr o receptor local. Con el local, dirección, puerto y clave opcional.
- Enlaces y textos nuevos para la clave. No volver a mostrar la clave entera en la página, como ahora.
- Guardar la clave nueva con otro nombre en NVS, para no enviar a Pelyr la de aisstream.
- Estado de la última consulta: bien, clave mala, límite alcanzado o sin barcos.
- Además: README, instalador web, ficha de MakerWorld, `docs/` y el texto de `release.yml`.

## Trabajo estimado

| Parte | Tiempo |
|---|---|
| Cliente Pelyr, reinicio y caducidad | 1 día |
| Web, portal, créditos y textos | 0,5-1 día |
| Receptor local AIS-catcher | 0,5 día (probarlo de verdad exige un receptor) |
| Pruebas en la placa, varias horas seguidas | 0,5 día |

Total: unos 3 días. Con la 1.43 en el instalador, algo más.

## Si Pelyr no confirma la cobertura

Receptor local como fuente principal y Open Waters como segunda, sin clave, para Noruega, Finlandia y las zonas con voluntarios. En ese caso hay que decir en el README y en MakerWorld que, fuera de ellas, hace falta un receptor.
