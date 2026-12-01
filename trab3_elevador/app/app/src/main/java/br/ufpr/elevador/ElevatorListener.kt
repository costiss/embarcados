package br.ufpr.elevador

interface ElevatorListener {
    fun onBrokerConnecting()
    fun onBrokerConnected()
    fun onBrokerDisconnected(attempt: Int, retryInMillis: Long)
    fun onState(state: ElevatorState, retained: Boolean)
    fun onResponse(response: CallResponse)
    fun onElevatorConnection(online: Boolean)
}
