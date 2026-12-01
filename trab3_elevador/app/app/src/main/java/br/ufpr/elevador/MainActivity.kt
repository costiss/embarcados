package br.ufpr.elevador

import android.os.Bundle
import android.widget.Button
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import androidx.lifecycle.lifecycleScope

class MainActivity : AppCompatActivity(R.layout.activity_main), ElevatorViewListener {

    private lateinit var controller: ElevatorController

    private lateinit var brokerStatus: TextView
    private lateinit var elevatorStatus: TextView
    private lateinit var elevatorState: TextView
    private lateinit var elevatorOrigin: TextView
    private lateinit var callResult: TextView
    private lateinit var callGround: Button
    private lateinit var callFirst: Button

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        ViewCompat.setOnApplyWindowInsetsListener(findViewById(R.id.screen)) { view, insets ->
            val bars = insets.getInsets(WindowInsetsCompat.Type.systemBars())
            view.setPadding(bars.left, bars.top, bars.right, bars.bottom)
            insets
        }

        brokerStatus = findViewById(R.id.brokerStatus)
        elevatorStatus = findViewById(R.id.elevatorStatus)
        elevatorState = findViewById(R.id.elevatorState)
        elevatorOrigin = findViewById(R.id.elevatorOrigin)
        callResult = findViewById(R.id.callResult)
        callGround = findViewById(R.id.callGround)
        callFirst = findViewById(R.id.callFirst)

        controller = ElevatorController(lifecycleScope, this)

        callGround.setOnClickListener { controller.call(0) }
        callFirst.setOnClickListener { controller.call(1) }
    }

    override fun onStart() {
        super.onStart()
        controller.start()
    }

    override fun onStop() {
        controller.stop()
        super.onStop()
    }

    override fun onViewState(view: ElevatorViewState) {
        brokerStatus.text = brokerText(view)
        elevatorStatus.text = getString(
            when (view.link) {
                ElevatorLink.UNKNOWN -> R.string.elevator_unknown
                ElevatorLink.ONLINE -> R.string.elevator_online
                ElevatorLink.OFFLINE -> R.string.elevator_offline
                ElevatorLink.NO_HEARTBEAT -> R.string.elevator_no_heartbeat
            }
        )

        val showState = view.broker == BrokerStatus.CONNECTED && view.link == ElevatorLink.ONLINE
        val state = view.state
        elevatorState.text = if (!showState) {
            getString(R.string.state_unavailable)
        } else {
            stateText(state)
        }
        elevatorOrigin.text = if (showState) originText(state) else getString(R.string.origin_none)

        callResult.text = callText(view)
        callGround.isEnabled = view.canCall
        callFirst.isEnabled = view.canCall
    }

    private fun brokerText(view: ElevatorViewState): String = when (view.broker) {
        BrokerStatus.CONNECTING -> getString(R.string.broker_connecting)
        BrokerStatus.CONNECTED -> getString(R.string.broker_connected)
        BrokerStatus.RECONNECTING ->
            getString(R.string.broker_reconnecting, view.retryInSeconds, view.attempt)
    }

    private fun stateText(state: ElevatorState?): String = when (state?.motion) {
        null -> getString(R.string.state_waiting)
        Motion.INICIANDO -> getString(R.string.state_starting)
        Motion.ERRO -> getString(R.string.state_error)
        Motion.PARADO -> state.floor?.let { getString(R.string.state_stopped_at, floorName(it)) }
            ?: getString(R.string.state_waiting)
        Motion.SUBINDO -> getString(R.string.state_going_up)
        Motion.DESCENDO -> getString(R.string.state_going_down)
    }

    private fun originText(state: ElevatorState?): String = when (state?.origin) {
        Origin.APP -> getString(R.string.origin_app)
        Origin.BOTAO -> getString(R.string.origin_button)
        null -> getString(R.string.origin_none)
    }

    private fun callText(view: ElevatorViewState): String {
        val floor = view.callFloor?.let { floorName(it) }.orEmpty()
        return when (view.callStatus) {
            CallStatus.NONE -> getString(R.string.call_none)
            CallStatus.WAITING -> getString(R.string.call_waiting, floor)
            CallStatus.ACCEPTED -> getString(R.string.call_accepted, floor)
            CallStatus.ALREADY_THERE -> getString(R.string.call_already_there, floor)
            CallStatus.BUSY -> getString(R.string.call_busy)
            CallStatus.INVALID -> getString(R.string.call_invalid)
            CallStatus.UNAVAILABLE -> getString(R.string.call_unavailable)
            CallStatus.NO_RESPONSE -> getString(R.string.call_no_response)
            CallStatus.SEND_FAILED -> getString(R.string.call_send_failed)
        }
    }

    private fun floorName(floor: Int): String =
        getString(if (floor == 0) R.string.floor_0 else R.string.floor_1)
}
