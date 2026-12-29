import React, { useState, useEffect, useRef } from "react";
import { Camera, Mic, MicOff, Video, VideoOff, Settings, ShieldCheck } from "lucide-react";
import { motion, AnimatePresence } from "motion/react";

interface SettingsModalProps {
  isOpen: boolean;
  onClose: () => void;
  devices: MediaDeviceInfo[];
  selectedVideo: string;
  selectedAudio: string;
  onVideoChange: (id: string) => void;
  onAudioChange: (id: string) => void;
}

export const SettingsModal: React.FC<SettingsModalProps> = ({ 
  isOpen, onClose, devices, selectedVideo, selectedAudio, onVideoChange, onAudioChange 
}) => {
  if (!isOpen) return null;

  const videoDevices = devices.filter(d => d.kind === "videoinput");
  const audioDevices = devices.filter(d => d.kind === "audioinput");

  return (
    <div className="fixed inset-0 bg-black/60 backdrop-blur-sm flex items-center justify-center z-50 p-4">
      <motion.div 
        initial={{ scale: 0.9, opacity: 0 }}
        animate={{ scale: 1, opacity: 1 }}
        className="bg-white rounded-3xl p-8 max-w-md w-full shadow-2xl"
      >
        <h2 className="text-3xl font-bold mb-6 text-gray-800">Inställningar</h2>
        
        <div className="space-y-6">
          <div>
            <label className="block text-sm font-semibold text-gray-500 uppercase tracking-wider mb-2">Kamera</label>
            <select 
              value={selectedVideo}
              onChange={(e) => onVideoChange(e.target.value)}
              className="w-full p-4 bg-gray-100 rounded-2xl text-xl border-2 border-transparent focus:border-blue-500 outline-none transition-all"
            >
              {videoDevices.map(d => (
                <option key={d.deviceId} value={d.deviceId}>{d.label || `Kamera ${d.deviceId.slice(0, 5)}`}</option>
              ))}
            </select>
          </div>

          <div>
            <label className="block text-sm font-semibold text-gray-500 uppercase tracking-wider mb-2">Mikrofon</label>
            <select 
              value={selectedAudio}
              onChange={(e) => onAudioChange(e.target.value)}
              className="w-full p-4 bg-gray-100 rounded-2xl text-xl border-2 border-transparent focus:border-blue-500 outline-none transition-all"
            >
              {audioDevices.map(d => (
                <option key={d.deviceId} value={d.deviceId}>{d.label || `Mikrofon ${d.deviceId.slice(0, 5)}`}</option>
              ))}
            </select>
          </div>
        </div>

        <button 
          onClick={onClose}
          className="mt-8 w-full bg-blue-600 text-white py-5 rounded-2xl text-2xl font-bold hover:bg-blue-700 active:scale-95 transition-all shadow-lg"
        >
          Färdig
        </button>
      </motion.div>
    </div>
  );
};
