import React from 'react';
import { LOGO_SRC } from '../assets/logo';

export type LogoVariant = 'purple-dark' | 'black' | 'purple-white' | 'white';

interface RadioScouterLogoProps {
  variant?: LogoVariant;
  className?: string;
  height?: number | string;
}

export const RadioScouterLogo: React.FC<RadioScouterLogoProps> = ({
  className = '',
  height = 42,
}) => {
  return (
    <img
      src={LOGO_SRC}
      alt="RadioScouter i Stockholm - SCØUT"
      className={`shrink-0 select-none object-contain ${className}`}
      style={{ height: typeof height === 'number' ? `${height}px` : height }}
    />
  );
};
