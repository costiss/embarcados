package br.ufpr.elevador

import java.util.UUID
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.delay
import kotlinx.coroutines.withContext
import org.eclipse.paho.client.mqttv3.IMqttDeliveryToken
import org.eclipse.paho.client.mqttv3.MqttCallback
import org.eclipse.paho.client.mqttv3.MqttClient
import org.eclipse.paho.client.mqttv3.MqttConnectOptions
import org.eclipse.paho.client.mqttv3.MqttException
import org.eclipse.paho.client.mqttv3.MqttMessage
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence

class ElevatorMqttClient(private val listener: ElevatorListener) {

    private val client = MqttClient(
        BrokerConfig.URL,
        "elevador-app-" + UUID.randomUUID().toString(),
        MemoryPersistence()
    )

    private val connectionLost = Channel<Unit>(Channel.CONFLATED)

    val isConnected: Boolean
        get() = client.isConnected

    suspend fun run(): Unit = withContext(Dispatchers.IO) {
        client.setCallback(MessageHandler())
        var attempt = 0
        try {
            while (true) {
                listener.onBrokerConnecting()
                try {
                    connectSubscribeAndQuery()
                    attempt = 0
                    connectionLost.receive()
                } catch (e: CancellationException) {
                    throw e
                } catch (_: MqttException) {
                    runCatching { if (client.isConnected) client.disconnectForcibly(0) }
                }
                attempt++
                val wait = backoffMillis(attempt)
                listener.onBrokerDisconnected(attempt, wait)
                delay(wait)
            }
        } finally {
            runCatching { if (client.isConnected) client.disconnect() }
            runCatching { client.close() }
        }
    }

    suspend fun publishCommand(id: String, floor: Int) = withContext(Dispatchers.IO) {
        val payload = """{"id":"$id","andar":$floor}"""
        client.publish(Topics.COMMAND, payload.encodeToByteArray(), QOS_COMMAND, false)
    }

    fun dropConnection() {
        runCatching { client.disconnectForcibly(0, 0) }
        connectionLost.trySend(Unit)
    }

    private fun connectSubscribeAndQuery() {
        val options = MqttConnectOptions().apply {
            userName = BrokerConfig.USER
            password = BrokerConfig.PASSWORD.toCharArray()
            isCleanSession = true
            isAutomaticReconnect = false
            connectionTimeout = 10
            keepAliveInterval = 30
            setHttpsHostnameVerificationEnabled(true)
        }
        connectionLost.tryReceive()
        client.connect(options)
        listener.onBrokerConnected()
        client.subscribe(
            arrayOf(Topics.STATE, Topics.RESPONSE, Topics.CONNECTION),
            intArrayOf(QOS_STATE, QOS_RESPONSE, QOS_CONNECTION)
        )
        client.publish(Topics.QUERY, Topics.QUERY_PAYLOAD.encodeToByteArray(), QOS_COMMAND, false)
    }

    private fun backoffMillis(attempt: Int): Long =
        minOf(BACKOFF_BASE_MS shl minOf(attempt - 1, 5), BACKOFF_MAX_MS)

    private inner class MessageHandler : MqttCallback {
        override fun messageArrived(topic: String, message: MqttMessage) {
            val text = message.payload.decodeToString()
            when (topic) {
                Topics.STATE -> ElevatorState.parse(text)?.let { listener.onState(it, message.isRetained) }
                Topics.RESPONSE -> CallResponse.parse(text)?.let { listener.onResponse(it) }
                Topics.CONNECTION -> when (text.trim()) {
                    Topics.ONLINE -> listener.onElevatorConnection(true)
                    Topics.OFFLINE -> listener.onElevatorConnection(false)
                }
            }
        }

        override fun connectionLost(cause: Throwable?) {
            connectionLost.trySend(Unit)
        }

        override fun deliveryComplete(token: IMqttDeliveryToken?) = Unit
    }

    private companion object {
        const val QOS_STATE = 0
        const val QOS_RESPONSE = 0
        const val QOS_CONNECTION = 0
        const val QOS_COMMAND = 1
        const val BACKOFF_BASE_MS = 1_000L
        const val BACKOFF_MAX_MS = 30_000L
    }
}
