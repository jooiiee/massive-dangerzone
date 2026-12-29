# Build stage: install all deps (incl. dev) and build client + server bundle
FROM node:22-slim AS build
WORKDIR /app
COPY package.json package-lock.json ./
RUN npm ci
COPY . .
RUN npm run build

# Runtime stage: production deps + built output only
FROM node:22-slim
WORKDIR /app
ENV NODE_ENV=production
COPY package.json package-lock.json ./
RUN npm ci --omit=dev && npm cache clean --force
COPY --from=build /app/dist ./dist
USER node
# Cloud Run sets $PORT (8080 by default); the server reads it
EXPOSE 8080
CMD ["node", "dist/server.cjs"]
