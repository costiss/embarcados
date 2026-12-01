package br.ufpr.elevador

import java.util.UUID
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import org.eclipse.paho.client.mqttv3.MqttException

class ElevatorController(
    private val scope: CoroutineScope,
    private val viewListener: ElevatorViewListener
) : ElevatorListener {

    private var mqtt: ElevatorMqttClient? = null

    private var broker = BrokerStatus.CONNECTING
    private var attempt = 0
    private var retryInSeconds = 0
    private var elevatorOnline: Boolean? = null
    private var state: ElevatorState? = null
    private var lastSeq = NO_SEQ
    private var lastLiveAt = 0L
    private var noHeartbeat = false
    private var callStatus = CallStatus.NONE
    private var callFloor: Int? = null
    private var pendingId: String? = null
    private var timeoutJob: Job? = null
    private var watchdogJob: Job? = null
    private var mainJob: Job? = null

    fun start() {
        if (mainJob != null) return
        val client = ElevatorMqttClient(this)
        mqtt = client
        mainJob = scope.launch(Dispatchers.IO) { client.run() }
        watchdogJob = scope.launch { watchHeartbeat() }
        render()
    }

    fun stop() {
        mainJob?.cancel()
        watchdogJob?.cancel()
        timeoutJob?.cancel()
        mainJob = null
        watchdogJob = null
        mqtt = null
        abandonPendingCall()
    }

    fun call(floor: Int) {
        if (!canCall()) return
        val id = UUID.randomUUID().toString()
        pendingId = id
        callFloor = floor
        callStatus = CallStatus.WAITING
        render()
        timeoutJob?.cancel()
        timeoutJob = scope.launch {
            delay(RESPONSE_TIMEOUT_MS)
            if (pendingId == id) {
                finishCall(CallStatus.NO_RESPONSE)
                mqtt?.dropConnection()
            }
        }
        scope.launch {
            try {
                mqtt?.publishCommand(id, floor) ?: throw MqttException(MqttException.REASON_CODE_CLIENT_NOT_CONNECTED.toInt())
            } catch (_: MqttException) {
                if (pendingId == id) {
                    timeoutJob?.cancel()
                    finishCall(CallStatus.SEND_FAILED)
                }
            }
        }
    }

    override fun onBrokerConnecting() {
        scope.launch {
            if (broker != BrokerStatus.RECONNECTING) broker = BrokerStatus.CONNECTING
            render()
        }
    }

    override fun onBrokerConnected() {
        scope.launch {
            broker = BrokerStatus.CONNECTED
            attempt = 0
            lastSeq = NO_SEQ
            lastLiveAt = now()
            noHeartbeat = false
            elevatorOnline = null
            state = null
            render()
        }
    }

    override fun onBrokerDisconnected(attempt: Int, retryInMillis: Long) {
        scope.launch {
            broker = BrokerStatus.RECONNECTING
            this@ElevatorController.attempt = attempt
            retryInSeconds = ((retryInMillis + 999) / 1000).toInt()
            abandonPendingCall()
            render()
        }
    }

    override fun onState(state: ElevatorState, retained: Boolean) {
        scope.launch {
            val accepted = state.motion == Motion.INICIANDO || state.seq >= lastSeq
            if (!accepted) return@launch
            lastSeq = state.seq
            this@ElevatorController.state = state
            if (!retained) {
                lastLiveAt = now()
                noHeartbeat = false
            }
            render()
        }
    }

    override fun onResponse(response: CallResponse) {
        scope.launch {
            if (response.id != pendingId) return@launch
            timeoutJob?.cancel()
            finishCall(
                when (response.result) {
                    CallResult.ACEITA -> CallStatus.ACCEPTED
                    CallResult.JA_NO_ANDAR -> CallStatus.ALREADY_THERE
                    CallResult.OCUPADO -> CallStatus.BUSY
                    CallResult.INVALIDA -> CallStatus.INVALID
                    CallResult.INDISPONIVEL -> CallStatus.UNAVAILABLE
                }
            )
        }
    }

    override fun onElevatorConnection(online: Boolean) {
        scope.launch {
            elevatorOnline = online
            if (online) {
                lastSeq = NO_SEQ
                lastLiveAt = now()
                noHeartbeat = false
            } else {
                abandonPendingCall()
            }
            render()
        }
    }

    private suspend fun watchHeartbeat() {
        while (true) {
            delay(WATCHDOG_PERIOD_MS)
            if (broker != BrokerStatus.CONNECTED) continue
            val stale = now() - lastLiveAt > HEARTBEAT_TIMEOUT_MS
            if (stale != noHeartbeat) {
                noHeartbeat = stale
                if (stale) abandonPendingCall()
                render()
            }
        }
    }

    private fun abandonPendingCall() {
        if (pendingId == null) return
        timeoutJob?.cancel()
        pendingId = null
        callStatus = CallStatus.NO_RESPONSE
    }

    private fun finishCall(status: CallStatus) {
        pendingId = null
        callStatus = status
        render()
    }

    private fun link(): ElevatorLink = when {
        elevatorOnline == false -> ElevatorLink.OFFLINE
        noHeartbeat -> ElevatorLink.NO_HEARTBEAT
        elevatorOnline == true || state != null -> ElevatorLink.ONLINE
        else -> ElevatorLink.UNKNOWN
    }

    private fun canCall(): Boolean =
        broker == BrokerStatus.CONNECTED &&
            link() == ElevatorLink.ONLINE &&
            state != null &&
            pendingId == null

    private fun render() {
        viewListener.onViewState(
            ElevatorViewState(
                broker = broker,
                attempt = attempt,
                retryInSeconds = retryInSeconds,
                link = link(),
                state = state,
                callStatus = callStatus,
                callFloor = callFloor,
                canCall = canCall()
            )
        )
    }

    private fun now(): Long = System.nanoTime() / 1_000_000

    private companion object {
        const val NO_SEQ = -1L
        const val RESPONSE_TIMEOUT_MS = 5_000L
        const val HEARTBEAT_TIMEOUT_MS = 15_000L
        const val WATCHDOG_PERIOD_MS = 1_000L
    }
}
