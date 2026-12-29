import React, { useState, useEffect } from "react";
import { Camera, Settings, ShieldCheck, Video } from "lucide-react";
import { motion } from "motion/react";
import { SettingsModal } from "./SettingsModal";
import { getRandomFruitName } from "../constants";

interface LandingPageProps {
  onJoin: (roomName: string, userName: string) => void;
}

export const LandingPage: React.FC<LandingPageProps> = ({ onJoin }) => {
  const [roomName] = useState("Vänner");
  const [userName] = useState(getRandomFruitName());
  const [isSettingsOpen, setIsSettingsOpen] = useState(false);
  const [devices, setDevices] = useState<MediaDeviceInfo[]>([]);
  const [selectedVideo, setSelectedVideo] = useState("");
  const [selectedAudio, setSelectedAudio] = useState("");
  const [hasPermission, setHasPermission] = useState(false);

  useEffect(() => {
    const checkPermissions = async () => {
      try {
        const devices = await navigator.mediaDevices.enumerateDevices();
        const hasLabel = devices.some(d => d.label !== "");
        if (hasLabel) {
          setHasPermission(true);
          setDevices(devices);
          const video = devices.find(d => d.kind === "videoinput");
          const audio = devices.find(d => d.kind === "audioinput");
          if (video) setSelectedVideo(video.deviceId);
          if (audio) setSelectedAudio(audio.deviceId);
        }
      } catch (err) {
        console.error("Error checking devices:", err);
      }
    };
    checkPermissions();
  }, []);

  const requestPermissions = async () => {
    try {
      const stream = await navigator.mediaDevices.getUserMedia({ video: true, audio: true });
      stream.getTracks().forEach(track => track.stop());
      setHasPermission(true);
      const devices = await navigator.mediaDevices.enumerateDevices();
      setDevices(devices);
    } catch (err) {
      console.error("Permission denied", err);
    }
  };

  const handleJoin = () => {
    onJoin(roomName, userName);
  };

  return (
    <div 
      className="min-h-screen bg-black flex items-center justify-center p-4 bg-cover bg-center bg-no-repeat"
      style={{ backgroundImage: `url('/fruitwebrtc_background.jpg')` }}
    >
      <motion.div 
        initial={{ opacity: 0, scale: 0.95 }}
        animate={{ opacity: 1, scale: 1 }}
        className="bg-white/15 backdrop-blur-xl p-8 md:p-12 rounded-[2rem] border border-white/20 shadow-2xl max-w-lg w-full text-center"
      >
        <h1 className="text-4xl md:text-5xl font-black text-white mb-10 drop-shadow-lg tracking-tight">
          Johans samtalsrum
        </h1>

        <div className="flex flex-col items-center gap-6">
          <button 
            onClick={handleJoin}
            className="bg-[#2F8F4E] hover:bg-[#267843] text-white py-6 px-10 rounded-[3rem] text-2xl md:text-3xl font-black shadow-xl transition-all hover:scale-105 active:scale-95 flex items-center gap-3"
          >
            Anslut till samtalet
          </button>

          <div className="flex flex-wrap items-center justify-center gap-4 mt-2">
            <button 
              onClick={requestPermissions}
              className={`bg-[#FF4D00] hover:bg-[#E64500] text-white py-4 px-8 rounded-[1.5rem] text-xl font-bold shadow-lg transition-all hover:scale-105 active:scale-95 flex items-center gap-2 ${hasPermission ? 'opacity-50 cursor-not-allowed' : ''}`}
              disabled={hasPermission}
            >
              {hasPermission ? 'Kamera klar' : 'Aktivera kamera'}
            </button>

            <button 
              onClick={() => setIsSettingsOpen(true)}
              className="bg-[#FF4D00] hover:bg-[#E64500] text-white py-4 px-8 rounded-[1.5rem] text-xl font-bold shadow-lg transition-all hover:scale-105 active:scale-95 flex items-center gap-2"
            >
              Inställningar
            </button>
          </div>
        </div>
      </motion.div>

      <SettingsModal 
        isOpen={isSettingsOpen}
        onClose={() => setIsSettingsOpen(false)}
        devices={devices}
        selectedVideo={selectedVideo}
        selectedAudio={selectedAudio}
        onVideoChange={setSelectedVideo}
        onAudioChange={setSelectedAudio}
      />
    </div>
  );
};
