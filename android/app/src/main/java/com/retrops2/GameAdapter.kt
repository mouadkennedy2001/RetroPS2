package com.retrops2

import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.TextView
import androidx.recyclerview.widget.RecyclerView
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

class GameAdapter(
    private val items: List<GameItem>,
    private val onAction: (GameItem) -> Unit,
    private val onRemove: ((GameItem) -> Unit)?,
    private val actionLabel: String = "Load"
) : RecyclerView.Adapter<GameAdapter.VH>() {

    class VH(v: View) : RecyclerView.ViewHolder(v) {
        val title: TextView = v.findViewById(R.id.tv_game_title)
        val meta: TextView = v.findViewById(R.id.tv_game_meta)
        val path: TextView = v.findViewById(R.id.tv_game_path)
        val btnPlay: Button = v.findViewById(R.id.btn_play_game)
        val btnRemove: Button = v.findViewById(R.id.btn_remove_game)
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH {
        val v = LayoutInflater.from(parent.context).inflate(R.layout.item_game_row, parent, false)
        return VH(v)
    }

    override fun onBindViewHolder(holder: VH, position: Int) {
        val item = items[position]
        holder.title.text = item.title
        val sizeMb = item.sizeBytes / (1024 * 1024)
        val last = if (item.lastPlayed > 0) {
            SimpleDateFormat("yyyy-MM-dd HH:mm", Locale.US).format(Date(item.lastPlayed))
        } else "Never"
        holder.meta.text = "Serial: ${item.serial} | Region: ${item.region} | ${sizeMb} MB | Last played: $last"
        holder.path.text = item.path
        holder.btnPlay.text = actionLabel
        holder.btnPlay.setOnClickListener { onAction(item) }
        holder.btnRemove.visibility = if (onRemove == null) View.GONE else View.VISIBLE
        holder.btnRemove.setOnClickListener { onRemove?.invoke(item) }
    }

    override fun getItemCount(): Int = items.size
}