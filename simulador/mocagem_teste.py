import paho.mqtt.client as mqtt
import threading

BROKER = "192.168.15.15"
PORT = 1885
TOPIC = "tcc/operacoes"

# ============================================
# Callback quando conecta
# ============================================

def on_connect(client, userdata, flags, reason_code, properties=None):
    if reason_code == 0:
        print("Conectado ao broker MQTT!")
        client.subscribe(TOPIC)
        print(f"Inscrito no tópico: {TOPIC}\n")
    else:
        print("Falha na conexão:", reason_code)

# ============================================
# Callback quando recebe mensagem
# ============================================

def on_message(client, userdata, msg):
    print(f"\n[RECEBIDO] {msg.topic} -> {msg.payload.decode()}")


client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)

client.on_connect = on_connect
client.on_message = on_message

client.connect(BROKER, PORT, 60)

threading.Thread(target=client.loop_forever, daemon=True).start()

while True:
    print("\n==============================")
    print("1 - Enviar ENTRADA")
    print("2 - Enviar SAIDA")
    print("3 - Enviar Chegou")
    print("0 - Sair")
    print("==============================")

    op = input("Escolha: ")

    if op == "1":
        client.publish(TOPIC, "ENTRADA")
        print("Mensagem ENTRADA enviada.")

    elif op == "2":
        client.publish(TOPIC, "SAIDA")
        print("Mensagem SAIDA enviada.")

    elif op == "3":
        client.publish(TOPIC, "Chegou")
        print("Mensagem Chegou enviada.")

    elif op == "0":
        break

    else:
        print("Opção inválida.")

client.disconnect()
