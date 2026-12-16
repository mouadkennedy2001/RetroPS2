package com.retrops2

import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.TextView
import androidx.recyclerview.widget.RecyclerView

class BiosAdapter(
    private val items: List<BiosItem>,
    private val onSelect: (BiosItem) -> Unit,
    private val onRemove: (BiosItem) -> Unit
) : RecyclerView.Adapter<BiosAdapter.VH>() {

    var activePath: String? = null

    class VH(v: View) : RecyclerView.ViewHolder(v) {
        val name: TextView = v.findViewById(R.id.tv_bios_name)
        val meta: TextView = v.findViewById(R.id.tv_bios_meta)
        val status: TextView = v.findViewById(R.id.tv_bios_valid)
        val btnSelect: Button = v.findViewById(R.id.btn_select_bios)
        val btnRemove: Button = v.findViewById(R.id.btn_remove_bios)
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH {
        val v = LayoutInflater.from(parent.context).inflate(R.layout.item_bios, parent, false)
        return VH(v)
    }

    override fun onBindViewHolder(holder: VH, position: Int) {
        val item = items[position]
        val active = item.path == activePath
        holder.name.text = if (active) "★ ${item.name}" else item.name
        holder.meta.text = "Region: ${item.region} | Version: ${item.version} | Size: ${item.sizeBytes / 1024} KB"
        holder.status.text = if (item.isValid) "Valid" else "Invalid: ${item.error}"
        holder.status.setTextColor(
            if (item.isValid) 0xFF66BB6A.toInt() else 0xFFEF5350.toInt()
        )
        holder.btnSelect.isEnabled = item.isValid
        holder.btnSelect.text = if (active) "Active" else "Select"
        holder.btnSelect.setOnClickListener { onSelect(item) }
        holder.btnRemove.setOnClickListener { onRemove(item) }
    }

    override fun getItemCount(): Int = items.size
}