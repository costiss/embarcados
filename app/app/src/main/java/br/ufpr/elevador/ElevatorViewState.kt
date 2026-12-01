package br.ufpr.elevador

enum class BrokerStatus { CONNECTING, CONNECTED, RECONNECTING }

enum class ElevatorLink { UNKNOWN, ONLINE, OFFLINE, NO_HEARTBEAT }

enum class CallStatus {
    NONE, WAITING, ACCEPTED, ALREADY_THERE, BUSY, INVALID, UNAVAILABLE, NO_RESPONSE, SEND_FAILED
}

data class ElevatorViewState(
    val broker: BrokerStatus = BrokerStatus.CONNECTING,
    val attempt: Int = 0,
    val retryInSeconds: Int = 0,
    val link: ElevatorLink = ElevatorLink.UNKNOWN,
    val state: ElevatorState? = null,
    val callStatus: CallStatus = CallStatus.NONE,
    val callFloor: Int? = null,
    val canCall: Boolean = false
)

interface ElevatorViewListener {
    fun onViewState(view: ElevatorViewState)
}
