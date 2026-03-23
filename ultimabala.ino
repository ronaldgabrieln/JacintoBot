#include <avr/wdt.h>
#include <math.h>

#pragma region Framework
#pragma region SETUP DEFINICIONES
// ── PUENTE H ──────────────────────────────────────────
#define BIN2  6
#define BIN1  7
#define AIN1  8
#define AIN2  9
#define PWMB  10
#define PWMA  11

// ── SENSORES (confirmados con tu prueba) ──────────────
#define SENSOR_FRONT_IZQ   A4
#define SENSOR_FRONT_DER   A3   // A2 y A3 reaccionan, usamos A3
#define SENSOR_LAT_IZQ     A5
#define SENSOR_LAT_DER     A1
#define SENSOR_SUELO_IZQ   A6   // A6 y A7 reaccionan, usamos A6
#define SENSOR_SUELO_DER   A0

// ── DIP SWITCHES (ajusta los pines si los identificas) ─
// Si no sabes los pines, conéctalos como INPUT_PULLUP
// y el switch activo = LOW
#define DIP1  2   // Modo debug
#define DIP2  3   // Estrategia de giro
#define DIP3  4   // Velocidad
#define DIP4  5   // Sensores laterales activos


#pragma endregion

#define UMBRAL_SUELO    70
#define UMBRAL_FRONT   500
#define UMBRAL_LAT     400

// ── CONFIGURACION (se lee del DIP al inicio) ──────────
bool modoDebug = false; //1
bool giroIzquierda = false;    // 2                                                                                                         
bool velocidadAlta = true; //3
bool lateralesActivos = true; //4

int VEL_ATAQUE = 255;
int VEL_NORMAL = 100;
int VEL_RETRO = 100;
int VEL_BUSQUEDA = 100;


class DcMotor {
private:
    int P1, P2, PWM;
public:

    bool On = false;
    bool Invert = false;

    void Begin() {
        pinMode(P1, OUTPUT);
        pinMode(P2, OUTPUT);
        pinMode(PWM, OUTPUT);
    }


    DcMotor(int p1, int p2, int pwm) : P1(p1), P2(p2), PWM(pwm) {
        P1 = p1; P2 = p2; PWM = pwm;
    }

    void Move(int vel) {

        if (Invert)
        {
            if (vel < 0) {
                digitalWrite(P1, LOW); digitalWrite(P2, HIGH);
                analogWrite(PWM, abs(vel));  // ✅ abs()
            }
            else if (vel > 0) {
                digitalWrite(P1, HIGH); digitalWrite(P2, LOW);
                analogWrite(PWM, abs(vel));
            }
            else {
                analogWrite(PWM, 0);
                digitalWrite(P1, LOW); digitalWrite(P2, LOW);
            }
        }
        else
        {
            if (vel < 0) {
                digitalWrite(P1, HIGH); digitalWrite(P2, LOW);
                analogWrite(PWM, abs(vel));  // ✅ abs()
            }
            else if (vel > 0) {
                digitalWrite(P1, LOW); digitalWrite(P2, HIGH);
                analogWrite(PWM, abs(vel));
            }
            else {
                analogWrite(PWM, 0);
                digitalWrite(P1, LOW); digitalWrite(P2, LOW);
            }
        }

    }
};

class Sensor
{
private:
    int pin;

public:
    Sensor(int p) : pin(p) {
        pin = p;
    }
    void Begin() {
        pinMode(pin, INPUT);
    }

    int Read() {
        return analogRead(pin);
    }

    bool DetectaUmbral(int umbral) {
        return (Read() < umbral);
    }

    void Print(String lol) {
        Serial.print("Sensor "); Serial.print(pin); Serial.print(lol); Serial.print(" | "); Serial.print(Read()); Serial.print("\n");
    }
};


#pragma region FUNCIONES DE PRUEBA MOVIMIENTO
/*
void reaccionarLateral() {
    bool lIzq = analogRead(SENSOR_LAT_IZQ) > UMBRAL_LAT;
    bool lDer = analogRead(SENSOR_LAT_DER) > UMBRAL_LAT;
    if (lIzq && !lDer)       girarIzquierda(VEL_NORMAL);
    else if (lDer && !lIzq)  girarDerecha(VEL_NORMAL);
    else                     motorAdelante(VEL_ATAQUE);
    delay(120);
}

void evadir() {
    bool bIzq = (analogRead(SENSOR_SUELO_IZQ) < UMBRAL_SUELO);
    bool bDer = (analogRead(SENSOR_SUELO_DER) < UMBRAL_SUELO);

    motorAtras(VEL_RETRO);
    unsigned long t = millis();
    while (millis() - t < 900) { wdt_reset(); }

    if (bIzq && !bDer)       girarDerecha(VEL_NORMAL);
    else if (bDer && !bIzq)  girarIzquierda(VEL_NORMAL);
    else                     girarDerecha(VEL_NORMAL);

    t = millis();
    while (millis() - t < 300) { wdt_reset(); }
}

*/

#pragma endregion


DcMotor motorA(AIN1, AIN2, PWMA);
DcMotor motorB(BIN1, BIN2, PWMB);

Sensor F_IZQ(SENSOR_FRONT_IZQ);
Sensor F_DER(SENSOR_FRONT_DER);
Sensor L_IZQ(SENSOR_LAT_IZQ);
Sensor L_DER(SENSOR_LAT_DER);
Sensor S_IZQ(SENSOR_SUELO_IZQ);
Sensor S_DER(SENSOR_SUELO_DER);

// ── SETUP ─────────────────────────────────────────────
void setup() {
    wdt_disable();
    Serial.begin(9600);

    motorA.Begin();
    motorB.Begin();
    F_IZQ.Begin();
    F_DER.Begin();
    L_IZQ.Begin();
    L_DER.Begin();
    S_IZQ.Begin();
    S_DER.Begin();

    motorA.Invert = true;
    motorB.Invert = true;
    motorA.Move(0);
    motorB.Move(0);




#pragma region DIP SWITCHES

    pinMode(DIP1, INPUT_PULLUP);
    pinMode(DIP2, INPUT_PULLUP);
    pinMode(DIP3, INPUT_PULLUP);
    pinMode(DIP4, INPUT_PULLUP);

    // Leer DIP al inicio
    modoDebug = (digitalRead(DIP1) == LOW);
    giroIzquierda = (digitalRead(DIP2) == LOW);
    velocidadAlta = (digitalRead(DIP3) == LOW);
    lateralesActivos = (digitalRead(DIP4) == LOW);


#pragma endregion

    // Ajustar velocidades segun DIP3
    if (velocidadAlta) {
        VEL_ATAQUE = 255;
        VEL_NORMAL = 130;
        VEL_RETRO = 120;
        VEL_BUSQUEDA = 110;
    }
    else {
        VEL_ATAQUE = 200;
        VEL_NORMAL = 90;
        VEL_RETRO = 90;
        VEL_BUSQUEDA = 90;
    }

    motorA.Move(0);
    motorB.Move(0);


    if (modoDebug) {
        Serial.begin(9600);
        Serial.println("=== MODO DEBUG ===");
        Serial.print("Giro: ");    Serial.println(giroIzquierda ? "IZQ" : "DER");
        Serial.print("Vel alta: "); Serial.println(velocidadAlta ? "SI" : "NO");
        Serial.print("Laterales: ");Serial.println(lateralesActivos ? "SI" : "NO");
        // En debug no arranca automaticamente, esperamos 10s
        delay(1000);
    }
    else {
        unsigned long t = millis();
        while (millis() - t < 5000) {}
    }


    Serial.print("alexa respondeme los mensajes");
    wdt_enable(WDTO_2S);

}

#pragma endregion

bool seHizoMierda = false;
bool panduroEnfrente = false;

void loop() {
    wdt_reset();

    if (modoDebug) {
        F_IZQ.Print("Frontal izq");
        F_DER.Print("Drontal Der");
        L_IZQ.Print("Lateral Izq");
        L_DER.Print("Lateral Der");
        S_IZQ.Print("Suelo Izq");
        S_DER.Print("Suelo Der");
        delay(200);
        return;
    }


    //programa ronald



    //calcular si hay panduro enfrente
    if (F_IZQ.DetectaUmbral(UMBRAL_FRONT) || F_DER.DetectaUmbral(UMBRAL_FRONT)) {
        panduroEnfrente = true;
    }
    else {
        panduroEnfrente = false;
    }

    //calcular si se fue alv el robot

    if (S_IZQ.DetectaUmbral(UMBRAL_SUELO) || S_DER.DetectaUmbral(UMBRAL_SUELO)) {
        seHizoMierda = true;
    }
    else {
        seHizoMierda = false;
    }



    if (!seHizoMierda) {
        if (panduroEnfrente) {
            // Atacar
            motorA.Move(VEL_ATAQUE);
            motorB.Move(VEL_ATAQUE);
            Serial.print("atacando");
        }
        else {
            // Buscar
            motorA.Move(VEL_BUSQUEDA);
            motorB.Move(VEL_BUSQUEDA);
            Serial.print("avanzando a buscar");
        }
    }
    else {
        motorA.Move(-VEL_ATAQUE);
        motorB.Move(-VEL_ATAQUE);
        Serial.print("retrocediendo");
    }






}
