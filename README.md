# Arrancador suave trifásico con Arduino y SCR

Control de un arrancador suave para un motor trifásico. Un Arduino envía el ángulo de disparo a tres tarjetas de SCR y lo cambia en rampa durante el arranque. Además mide las RPM con un sensor Hall.

*English summary: three-phase soft starter controller. An Arduino Mega sends the SCR firing angle (180°→0°, mapped to one byte) over a shared serial bus to three phase boards, with a configurable linear ramp. It measures RPM with a Hall sensor and is controlled with serial commands.*

## Funcionamiento

- **Ángulo de disparo:** se convierte de 180°–0° a un byte (0–255) y se envía por **Serial2 (TX2, 9600 baudios)** a las 3 tarjetas de SCR, que comparten el bus.
- **Rampa lineal:** lleva el ángulo de inicio a 0° en el tiempo indicado.
- **Medición de RPM:** sensor Hall en el pin 2 (interrupción), con RPM = pulsos × 120 cada 500 ms.
- **Comandos por el monitor serie:**

| Comando | Acción |
|---|---|
| `START,<ms>,<ángulo>` | Arranque en rampa durante `<ms>` desde `<ángulo>` |
| `STOP` | Detiene el motor |
| `STATUS` | Responde `STATUS,<RAMPING/READY>,<ángulo>,<rpm>` |
| `<número>` | Fija directamente un ángulo |

## Hardware

- **Arduino Mega 2560.** El código usa `Serial2`, que el Arduino UNO no tiene, aunque la carpeta se llame `arrancador_suave_UNO`.
- 3 tarjetas de disparo de SCR, una por fase. Reciben el ángulo por el bus serie; su firmware no está en este repositorio.
- Sensor de efecto Hall para las RPM.

> **Seguridad:** el circuito de potencia trabaja con tensión de red. Las tarjetas de SCR deben tener aislamiento galvánico (optoacopladores) y las pruebas se hacen con protecciones.

## Autor

Jhonier Antonio Mena Walteros, Ingeniería Electrónica, UPTC Sogamoso.
