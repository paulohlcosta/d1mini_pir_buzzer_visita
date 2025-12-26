/* 
 *  Sistema de iluminação 
 *  com sensor de movimento
 *  com Log (online) de acionamento
 *  com botão para desarme
 *  buzzer passivo (PC)
 *
 * comportamento quando está armado:
 * sensor PIR aciona iluminacao e buzzer, envia REQUEST.

 * comportamento quando está desarmado:
 * sensor PIR aciona iluminação durante o loop

 * ajuste o tempo de voltar ao normal apos sair do sensor, diretamente no sensor

 * PINO D3: Não pode estar aterrado durante o boot (flash mode)
 * PINO D4: Não pode estar aterrado durante o boot (LED_BUILTIN)
 
 Ao iniciar: toca uma musica indicando que fez a conexao corretamente.
 A luz fica acesa. 
 Aguarda 1 minuto para iniciar o monitoramento.
 Toca 1 bipe indicando que iniciou o monitoramento.

>>>>>>>>>> TO-DO: 
corrigir problema que ele para de apitar depois do PIR ficar LOW de volta

 */

//#define DEBUG  // Comente esta linha para desativar a depuração

#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include <credentials.h>

#define pirPin D1 //D1
#define buzzerPin D2 // amarelo
#define buttonPin D4 // marrom // D4=GPIO2=LED_BUILTIN
#define lumination D5 // laranja 
#define switch1 D6
#define switch2 D7 // D6 e D7 são conectados ao mesmo botão

#define NOTE_C4  262
#define NOTE_G3  196
#define NOTE_A3  220
#define NOTE_B3  247

bool luzAcesa = false;
bool armado = false;
unsigned long ultimoCheck = 0;
const unsigned long duracaoCheck = 2 * 60 * 60 * 1000; // 2 horas em milissegundos, tempo desarmado
const unsigned long tempoMinimoBotao = 1500; // 1,5 segundos em milissegundos

int status = WL_IDLE_STATUS; //not required.
int myFlag = 1;

unsigned long tempoInicial;
const unsigned long duracao = 2 * 60 * 60 * 1000; // 2 horas em milissegundos

enum Estado {
  ESPERANDO_MOVIMENTO,
  MOVIMENTO_DETECTADO,
  BOTAO_PRESSIONADO
};

Estado estado = ESPERANDO_MOVIMENTO;

void setupWifi() {
  digitalWrite(lumination, HIGH); //acende luzes enquanto estiver conectando
  // Connect to WPA/WPA2 network. Change this line if using open or WEP network:
  WiFi.mode(WIFI_STA);
  status = WiFi.begin(ssid, password);    

  #ifdef DEBUG
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(ssid);  
  #endif

   // Wait for connection
   while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    #ifdef DEBUG 
      Serial.print("."); 
    #endif
   }
   
  #ifdef DEBUG
    Serial.println("Connected to wifi");
    Serial.println(ssid);
  #endif
  digitalWrite(lumination, LOW); //apaga as luzes
}

int sendHTTPRequest(String str_send = "MOTION") {
  String url = url_orig + String(ESP.getChipId()) + "&notes=";
  digitalWrite(lumination, HIGH);
  url += str_send;
  #ifdef DEBUG
    Serial.println("Time to make a HTTP request. URL: ");
    Serial.println(url);
    Serial.println("Button / Switch / Pir states: ");
    bool flag_buttonPin = digitalRead(buttonPin);
    bool flag_switch1 = digitalRead(switch1);
    bool flag_pirPin = digitalRead(pirPin);
    Serial.println(flag_buttonPin);
    Serial.println(flag_switch1);
    Serial.println(flag_pirPin);
  #endif 
  WiFi.begin(ssid, password);       // Conecte-se à rede WiFi
  while (WiFi.status() != WL_CONNECTED) {  delay(500); Serial.print(".");  }
  delay(1000);

  HTTPClient http;
  WiFiClient client;
  http.begin(client, url);  
  int httpResponseCode = http.GET();
  while(httpResponseCode != 200) {
    #ifdef DEBUG 
      Serial.print("HTTP request failed. Code: "); Serial.println(httpResponseCode);
    #endif
    delay(500);
    httpResponseCode = http.GET();
  }
  String payload = http.getString(); // Get the response payload
  #ifdef DEBUG
    Serial.print("HTTP request successful. Server response: ");
    Serial.println(payload);
  #endif
  delay(1000);
  http.end();
  WiFi.disconnect();  
  #ifdef DEBUG 
    Serial.println("WiFi desconectado");
  #endif
  digitalWrite(lumination,LOW);
  return true;
}  

void music() {
  int melody[] = {  NOTE_C4, NOTE_G3, NOTE_G3, NOTE_A3, NOTE_G3, 0, NOTE_B3, NOTE_C4  };
  int noteDurations[] = {   4, 8, 8, 4, 4, 4, 4, 4   };

  for (int thisNote = 0; thisNote < 8; thisNote++) {
  
    int noteDuration = 1000 / noteDurations[thisNote];
    tone(buzzerPin, melody[thisNote], noteDuration);

    int pauseBetweenNotes = noteDuration * 1.30;
    delay(pauseBetweenNotes);
    // stop the tone playing:
    noTone(buzzerPin);

      /********** DESATIVAR COM BOTAO ********/
    bool buttonState = false;
    buttonState = digitalRead(buttonPin);
    if (buttonState == LOW) {
      thisNote = 8;
      armado = false;
      digitalWrite(lumination, LOW);
      delay(10000);
    }
  }
}

void beep2() {
  tone(buzzerPin, 1000); delay(300); noTone(buzzerPin); delay(300);
  tone(buzzerPin, 1000); delay(300); noTone(buzzerPin); //emitir 2 bipes
}

void setup() {
  pinMode(pirPin, INPUT);
  pinMode(switch1, INPUT);
  pinMode(switch2, OUTPUT); digitalWrite(switch2, LOW);
  pinMode(lumination, OUTPUT); digitalWrite(lumination, HIGH);
  pinMode(buttonPin, INPUT_PULLUP);
  setupWifi();
  if (digitalRead(switch1) == LOW) {
    armado = true;
    sendHTTPRequest("boot_armed");
  } 
  else {
    armado = false;
    sendHTTPRequest("disarmboot");
  }
  WiFi.disconnect();
  music();
  #ifdef DEBUG
    Serial.begin(115200);  Serial.println("..."); Serial.println("..."); Serial.println("Sketch filename: " __FILE__);
    Serial.print("Data de compilação: "); Serial.print(__DATE__); Serial.println(__TIME__);
    Serial.println("WiFi desconectado");
  #endif
  for (int i = 0; i < 6; i++) { //aguarda 1 minutos para iniciar monitoramento
    digitalWrite(lumination, LOW); delay(500); 
    digitalWrite(lumination, HIGH); delay(9500);
  }
  tone(buzzerPin, 1200);  delay(100);  noTone(buzzerPin); // Apita indicando inicio do monitoramento
}
